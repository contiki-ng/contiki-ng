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
 *         Check the CoAP example server activates the LED resource from LEDS_COUNT.
 */

#include "contiki.h"
#include "unit-test.h"
#include "coap-engine.h"
#include "dev/leds.h"

#include <stdio.h>
#include <string.h>

#undef AUTOSTART_PROCESSES
#define AUTOSTART_PROCESSES(...)
#include "coap-example-server.c"
#undef AUTOSTART_PROCESSES

PROCESS(run_tests, "CoAP LED resource unit tests");
struct process * const autostart_processes[] = { &run_tests, NULL };

/* Stand-in for a platform LED. */
const leds_t leds_arch_leds[] = {
  {
    .pin = 0,
    .negative_logic = false,
  },
};
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_led_resource,
                   "The server activates the toggle resource from LEDS_COUNT");
UNIT_TEST(test_led_resource)
{
  static coap_resource_t *resource;
  static bool found;

  UNIT_TEST_BEGIN();

  found = false;
  for(resource = coap_get_first_resource();
      resource != NULL;
      resource = coap_get_next_resource(resource)) {
    if(resource->url != NULL && strcmp(resource->url, "actuators/toggle") == 0) {
      found = true;
      break;
    }
  }
  UNIT_TEST_ASSERT(found);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  static struct etimer wait;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  process_start(&er_example_server, NULL);
  process_poll(&er_example_server);
  etimer_set(&wait, CLOCK_SECOND / 10);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_TIMER && etimer_expired(&wait));

  UNIT_TEST_RUN(test_led_resource);

  if(!UNIT_TEST_PASSED(test_led_resource)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
