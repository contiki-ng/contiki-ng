/*
 * Copyright (c) 2026, RISE Research Institutes of Sweden AB.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
 * USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 */

/**
 * \file
 *         Unit tests for the access check on LwM2M writes.
 *
 *         Requests go through the LwM2M CoAP handler, as they would from
 *         the network. The Security object's resources are create-only,
 *         so a write to an existing instance must be refused whatever
 *         the content format and whether or not the request has a token.
 *         A writable resource, the Server object's lifetime, is the
 *         control: it must still accept the same kind of write. A request
 *         that creates an instance may write its create-only resources,
 *         but a later request may not, even with the same token.
 *         Deleting a Security instance must report whether it existed.
 */

#include "contiki.h"
#include "coap.h"
#include "coap-engine.h"
#include "lwm2m-engine.h"
#include "lwm2m-security.h"
#include "lwm2m-server.h"
#include "unit-test.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "LwM2M write check unit tests");
AUTOSTART_PROCESSES(&run_tests);

static const uint8_t key[] = "original";
static lwm2m_security_server_t *security;
static lwm2m_server_t *server;

static uint8_t request_buf[COAP_MAX_HEADER_SIZE + 64];
static uint8_t response_buf[128];
static uint16_t mid;
/*---------------------------------------------------------------------------*/
/*
 * Sends a request with the given method, path, content format (or none, if
 * format is negative), token and payload through the CoAP handlers, and
 * returns the response code.
 */
static unsigned
send_request(coap_method_t method, const char *path, int format,
             const uint8_t *token, size_t token_len,
             const uint8_t *payload, size_t payload_len)
{
  coap_message_t request;
  coap_message_t response;
  size_t len;

  coap_init_message(&request, COAP_TYPE_CON, method, ++mid);
  coap_set_header_uri_path(&request, path);
  if(format >= 0) {
    coap_set_header_content_format(&request, format);
  }
  if(token_len > 0) {
    coap_set_token(&request, token, token_len);
  }
  coap_set_payload(&request, payload, payload_len);
  len = coap_serialize_message(&request, request_buf);

  /* Parse it back, so that the handler sees what the network would give. */
  if(len == 0 || coap_parse_message(&request, request_buf, len) != NO_ERROR) {
    return 0;
  }
  coap_init_message(&response, COAP_TYPE_ACK, CHANGED_2_04, request.mid);
  coap_call_handlers(&request, &response, response_buf, sizeof(response_buf),
                     NULL);
  return response.code;
}
/*---------------------------------------------------------------------------*/
static unsigned
put(const char *path, int format, const uint8_t *token, size_t token_len,
    const uint8_t *payload, size_t payload_len)
{
  return send_request(COAP_PUT, path, format, token, token_len,
                      payload, payload_len);
}
/*---------------------------------------------------------------------------*/
static lwm2m_security_server_t *
find_security(uint16_t instance_id)
{
  lwm2m_security_server_t *s;

  for(s = lwm2m_security_get_first(); s != NULL;
      s = lwm2m_security_get_next(s)) {
    if(s->instance.instance_id == instance_id) {
      return s;
    }
  }
  return NULL;
}
/*---------------------------------------------------------------------------*/
static bool
has_seed_key(const lwm2m_security_server_t *s)
{
  return s != NULL && s->secret_key_len == 4 &&
         memcmp(s->secret_key, "seed", 4) == 0;
}
/*---------------------------------------------------------------------------*/
static bool
key_unchanged(void)
{
  return security->secret_key_len == sizeof(key) - 1 &&
         memcmp(security->secret_key, key, sizeof(key) - 1) == 0;
}
/*---------------------------------------------------------------------------*/
static const uint8_t token[] = { 0x12, 0x34 };
static const uint8_t evil[] = "evil";
/* TLV resource 5 (the secret key) with the four-byte value "evil". */
static const uint8_t evil_tlv[] = { 0xc4, 0x05, 'e', 'v', 'i', 'l' };
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_text_write_to_key,
                   "a plain-text write to the secret key is refused");
UNIT_TEST(test_text_write_to_key)
{
  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(put("0/0/5", TEXT_PLAIN, token, sizeof(token),
                       evil, sizeof(evil) - 1) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(key_unchanged());

  /* With no Content-Format, the engine assumes plain text. */
  UNIT_TEST_ASSERT(put("0/0/5", -1, token, sizeof(token),
                       evil, sizeof(evil) - 1) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(key_unchanged());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_untokened_write_to_key,
                   "a write without a token does not pass as a creation");
UNIT_TEST(test_untokened_write_to_key)
{
  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(put("0/0/5", TEXT_PLAIN, NULL, 0,
                       evil, sizeof(evil) - 1) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(key_unchanged());

  UNIT_TEST_ASSERT(put("0/0/5", LWM2M_TLV, NULL, 0,
                       evil_tlv, sizeof(evil_tlv)) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(key_unchanged());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_tlv_write_to_key,
                   "a TLV write to the secret key is refused");
UNIT_TEST(test_tlv_write_to_key)
{
  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(put("0/0/5", LWM2M_TLV, token, sizeof(token),
                       evil_tlv, sizeof(evil_tlv)) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(key_unchanged());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_write_after_create,
                   "only the creating request may write create-only resources");
UNIT_TEST(test_write_after_create)
{
  /* TLV resource 5 (the secret key) with the four-byte value "seed". */
  static const uint8_t seed_tlv[] = { 0xc4, 0x05, 's', 'e', 'e', 'd' };

  UNIT_TEST_BEGIN();

  /* Created by a request without a token; a later one has none either. */
  UNIT_TEST_ASSERT(put("0/1", LWM2M_TLV, NULL, 0,
                       seed_tlv, sizeof(seed_tlv)) == CHANGED_2_04);
  UNIT_TEST_ASSERT(has_seed_key(find_security(1)));
  UNIT_TEST_ASSERT(put("0/1", LWM2M_TLV, NULL, 0,
                       evil_tlv, sizeof(evil_tlv)) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(has_seed_key(find_security(1)));

  /* Created by a request with a token; a later one uses the same token. */
  UNIT_TEST_ASSERT(put("0/2", LWM2M_TLV, token, sizeof(token),
                       seed_tlv, sizeof(seed_tlv)) == CHANGED_2_04);
  UNIT_TEST_ASSERT(has_seed_key(find_security(2)));
  UNIT_TEST_ASSERT(put("0/2", LWM2M_TLV, token, sizeof(token),
                       evil_tlv, sizeof(evil_tlv)) == METHOD_NOT_ALLOWED_4_05);
  UNIT_TEST_ASSERT(has_seed_key(find_security(2)));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_delete_security,
                   "deleting a Security instance reports whether it existed");
UNIT_TEST(test_delete_security)
{
  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(find_security(2) != NULL);
  UNIT_TEST_ASSERT(send_request(COAP_DELETE, "0/2", -1, NULL, 0,
                                NULL, 0) == DELETED_2_02);
  UNIT_TEST_ASSERT(find_security(2) == NULL);
  UNIT_TEST_ASSERT(send_request(COAP_DELETE, "0/2", -1, NULL, 0,
                                NULL, 0) == NOT_FOUND_4_04);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_text_write_to_writable,
                   "a plain-text write to a writable resource is accepted");
UNIT_TEST(test_text_write_to_writable)
{
  static const uint8_t lifetime[] = "120";

  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(put("1/0/1", TEXT_PLAIN, token, sizeof(token),
                       lifetime, sizeof(lifetime) - 1) == CHANGED_2_04);
  UNIT_TEST_ASSERT(server->lifetime == 120);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  lwm2m_engine_init();
  lwm2m_security_init();
  lwm2m_server_init();

  security = lwm2m_security_add_server(0, 1, (const uint8_t *)"coap://[fd00::1]",
                                       16);
  server = lwm2m_server_add(0, 1, 300);
  if(security == NULL || server == NULL ||
     !lwm2m_security_set_server_psk(security, (const uint8_t *)"id", 2,
                                    key, sizeof(key) - 1)) {
    printf("=check-me= FAILED to set up the objects\n");
    printf("=check-me= DONE\n");
    PROCESS_EXIT();
  }

  UNIT_TEST_RUN(test_text_write_to_key);
  UNIT_TEST_RUN(test_untokened_write_to_key);
  UNIT_TEST_RUN(test_tlv_write_to_key);
  UNIT_TEST_RUN(test_write_after_create);
  UNIT_TEST_RUN(test_delete_security);
  UNIT_TEST_RUN(test_text_write_to_writable);

  if(!UNIT_TEST_PASSED(test_text_write_to_key) ||
     !UNIT_TEST_PASSED(test_untokened_write_to_key) ||
     !UNIT_TEST_PASSED(test_tlv_write_to_key) ||
     !UNIT_TEST_PASSED(test_write_after_create) ||
     !UNIT_TEST_PASSED(test_delete_security) ||
     !UNIT_TEST_PASSED(test_text_write_to_writable)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
