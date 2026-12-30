/*
 * Copyright (c) 2026, RISE Research Institutes of Sweden AB.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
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
 *         Tests that a ctimer set again after its timer event was posted
 *         runs its callback at the new expiration time, not at once.
 */
#include "contiki.h"
#include "unit-test/unit-test.h"
#include <stdio.h>

PROCESS(test_ctimer_process, "test");
AUTOSTART_PROCESSES(&test_ctimer_process);

#define FIRST_INTERVAL (CLOCK_SECOND / 10)
#define NEW_INTERVAL (CLOCK_SECOND / 2)

/*
 * How early or late the callback may run. Generous, so that a loaded
 * host does not make the test flaky, but well below NEW_INTERVAL.
 */
#define SLACK (CLOCK_SECOND / 10)

static struct ctimer first, second;
static clock_time_t set_again_at;
static clock_time_t second_ran_at;
static int second_runs;
/*---------------------------------------------------------------------------*/
static void
second_callback(void *ptr)
{
  second_runs++;
  second_ran_at = clock_time();
  process_poll(&test_ctimer_process);
}
/*---------------------------------------------------------------------------*/
static void
first_callback(void *ptr)
{
  /*
   * Both ctimers expired together, so the timer event of the second one
   * has already been posted. Setting it again must postpone its callback.
   */
  set_again_at = clock_time();
  ctimer_set(&second, NEW_INTERVAL, second_callback, NULL);
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(set_again_after_expiry,
                   "A ctimer set again after it expired waits for its new time");
UNIT_TEST(set_again_after_expiry)
{
  clock_time_t delay = second_ran_at - set_again_at;

  UNIT_TEST_BEGIN();

  printf("second callback ran %d time(s), %lu ticks after being set again\n",
         second_runs, (unsigned long)delay);
  UNIT_TEST_ASSERT(second_runs == 1);
  UNIT_TEST_ASSERT(delay + SLACK >= NEW_INTERVAL);
  UNIT_TEST_ASSERT(delay <= NEW_INTERVAL + SLACK);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_ctimer_process, ev, data)
{
  static struct etimer after;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  /*
   * The etimer list is last in, first out, so the timer event of the
   * ctimer set last is posted first.
   */
  ctimer_set(&second, FIRST_INTERVAL, second_callback, NULL);
  ctimer_set(&first, FIRST_INTERVAL, first_callback, NULL);

  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);

  /* Wait past the new expiration time to catch a second run. */
  etimer_set(&after, NEW_INTERVAL);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_TIMER && etimer_expired(&after));

  UNIT_TEST_RUN(set_again_after_expiry);

  if(!UNIT_TEST_PASSED(set_again_after_expiry)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
