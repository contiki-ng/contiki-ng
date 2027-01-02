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
 *         Unit tests for the LwM2M Block1 response.
 */

#include "contiki.h"
#include "unit-test.h"
#include "lwm2m-engine.h"
#include "coap-engine.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "LwM2M Block1 unit tests");
AUTOSTART_PROCESSES(&run_tests);

extern coap_handler_t lwm2m_handler;

static lwm2m_status_t
write_callback(lwm2m_object_instance_t *instance,
               lwm2m_context_t *context)
{
  return LWM2M_STATUS_OK;
}

static lwm2m_object_instance_t test_instance = {
  .object_id = 3300,
  .instance_id = 0,
  .callback = write_callback,
};
/*---------------------------------------------------------------------------*/
static coap_handler_status_t
handle_write(int32_t *offset, uint32_t block_num, uint16_t block_size,
             coap_message_t *response)
{
  static coap_message_t request;
  static uint8_t response_buffer[64];
  static const uint8_t payload[] = "1";

  coap_init_message(&request, COAP_TYPE_CON, COAP_PUT, 0x1234);
  coap_set_header_uri_path(&request, "3300/0/5700");
  coap_set_header_content_format(&request, LWM2M_TEXT_PLAIN);
  coap_set_header_block1(&request, block_num, 0, block_size);
  coap_set_payload(&request, payload, sizeof(payload) - 1);
  coap_init_message(response, COAP_TYPE_ACK, CHANGED_2_04, 0x1234);

  return lwm2m_handler.handler(&request, response, response_buffer,
                               sizeof(response_buffer), offset);
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_block1_response,
                   "A continued Block1 write echoes the request block number and size");
UNIT_TEST(test_block1_response)
{
  static coap_message_t response;
  static uint32_t block_num;
  static uint16_t block_size;
  static int32_t offset;
  static coap_handler_status_t status;

  UNIT_TEST_BEGIN();

  offset = 64;
  status = handle_write(&offset, 7, 32, &response);

  UNIT_TEST_ASSERT(status == COAP_HANDLER_STATUS_PROCESSED);
  UNIT_TEST_ASSERT(coap_get_header_block1(&response, &block_num, NULL,
                                          &block_size, NULL));
  UNIT_TEST_ASSERT(block_num == 7);
  UNIT_TEST_ASSERT(block_size == 32);
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  static coap_message_t response;
  static int32_t offset;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  lwm2m_engine_init();
  lwm2m_engine_add_object(&test_instance);

  /* Prime the stack with the parsed Block1 option of an initial block. */
  offset = 0;
  handle_write(&offset, 3, 64, &response);

  UNIT_TEST_RUN(test_block1_response);

  if(!UNIT_TEST_PASSED(test_block1_response)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
