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
 *         Unit tests for the LwM2M registration Block1 size.
 */

#include "contiki.h"
#include "unit-test.h"
#include "lwm2m-engine.h"
#include "lwm2m-rd-client.h"
#include "coap.h"
#include "coap-endpoint.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "LwM2M RD block size unit tests");
AUTOSTART_PROCESSES(&run_tests);

#define NUM_OBJECTS 14

static lwm2m_status_t
object_callback(lwm2m_object_instance_t *instance,
                lwm2m_context_t *context)
{
  return LWM2M_STATUS_OK;
}

static lwm2m_object_instance_t objects[NUM_OBJECTS];
static lwm2m_session_info_t session;
static coap_endpoint_t server_ep;
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_block1_size,
                   "The registration Block1 size matches the request payload");
UNIT_TEST(test_block1_size)
{
  static uint32_t block_num;
  static uint32_t block_offset;
  static uint16_t block_size;
  static const uint8_t *payload;
  static int payload_len;

  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(coap_get_header_block1(session.request, &block_num, NULL,
                                          &block_size, &block_offset));
  payload_len = coap_get_payload(session.request, &payload);
  UNIT_TEST_ASSERT(payload_len == COAP_MAX_CHUNK_SIZE);
  UNIT_TEST_ASSERT(block_size == COAP_MAX_CHUNK_SIZE);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  static struct etimer wait;
  static int i;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  lwm2m_engine_init();
  for(i = 0; i < NUM_OBJECTS; i++) {
    memset(&objects[i], 0, sizeof(objects[i]));
    objects[i].object_id = 3300 + i;
    objects[i].instance_id = 0;
    objects[i].callback = object_callback;
    lwm2m_engine_add_object(&objects[i]);
  }

  memset(&server_ep, 0, sizeof(server_ep));
  uip_ip6addr(&server_ep.ipaddr, 0xfd00, 0, 0, 0, 0, 0, 0, 1);
  server_ep.port = UIP_HTONS(COAP_DEFAULT_PORT);

  lwm2m_rd_client_init("test");
  lwm2m_rd_client_register_with_server(&session, &server_ep,
                                       LWM2M_RD_CLIENT_LWM2M_SERVER);

  etimer_set(&wait, 2 * CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_TIMER && etimer_expired(&wait));

  UNIT_TEST_RUN(test_block1_size);

  if(!UNIT_TEST_PASSED(test_block1_size)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
