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

/*
 * Checks that the Cooja mote runs rtimers that are already due when they
 * are set, or that fall due while an rtimer callback busy-waits, and that
 * the mote's clock never goes backwards when it does.
 */

#include "contiki.h"
#include "sys/rtimer.h"
#include "sys/log.h"

#define LOG_MODULE "RtimerLate"
#define LOG_LEVEL LOG_LEVEL_INFO

/* How much later than the busy-wait an rtimer may run, in microseconds. */
#define MAX_DELAY_US 1000

static struct rtimer first, second;
static rtimer_clock_t t_set, t_fired, t_wait_end;
static bool fired;
static bool failed;

PROCESS(node_process, "Late rtimer test");
AUTOSTART_PROCESSES(&node_process);
/*---------------------------------------------------------------------------*/
static void
note_fired(struct rtimer *t, void *ptr)
{
  t_fired = RTIMER_NOW();
  fired = true;
}
/*---------------------------------------------------------------------------*/
static void
set_second_and_wait(struct rtimer *t, void *ptr)
{
  t_set = RTIMER_NOW();
  rtimer_set(&second, t_set + US_TO_RTIMERTICKS(500), 0, note_fired, NULL);
  RTIMER_BUSYWAIT(US_TO_RTIMERTICKS(2000));
  t_wait_end = RTIMER_NOW();
}
/*---------------------------------------------------------------------------*/
static void
check(const char *name, rtimer_clock_t earliest)
{
  if(!fired) {
    LOG_ERR("%s: the rtimer did not run\n", name);
    failed = true;
  } else if(RTIMER_CLOCK_LT(t_fired, earliest)) {
    LOG_ERR("%s: the rtimer ran at %ld us, before %ld us\n", name,
            (long)RTIMERTICKS_TO_US(t_fired - t_set),
            (long)RTIMERTICKS_TO_US(earliest - t_set));
    failed = true;
  } else if(RTIMER_CLOCK_LT(earliest + US_TO_RTIMERTICKS(MAX_DELAY_US),
                            t_fired)) {
    LOG_ERR("%s: the rtimer ran at %ld us, too late\n", name,
            (long)RTIMERTICKS_TO_US(t_fired - t_set));
    failed = true;
  } else {
    LOG_INFO("%s: ok\n", name);
  }
  fired = false;
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(node_process, ev, data)
{
  static struct etimer et;

  PROCESS_BEGIN();

  etimer_set(&et, CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));

  /* An rtimer that falls due while an rtimer callback busy-waits. */
  rtimer_set(&first, RTIMER_NOW() + US_TO_RTIMERTICKS(1000), 0,
             set_second_and_wait, NULL);
  etimer_set(&et, CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  check("due during a busy-wait", t_wait_end);

  /* An rtimer set to a time that has passed. */
  t_set = RTIMER_NOW();
  rtimer_set(&second, t_set - US_TO_RTIMERTICKS(100), 0, note_fired, NULL);
  etimer_set(&et, CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  check("set in the past", t_set);

  /* The same, followed by a busy-wait in the process thread. */
  t_set = RTIMER_NOW();
  rtimer_set(&second, t_set - US_TO_RTIMERTICKS(100), 0, note_fired, NULL);
  RTIMER_BUSYWAIT(US_TO_RTIMERTICKS(300));
  etimer_set(&et, CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  check("set in the past, then a busy-wait", t_set);

  LOG_INFO("Late rtimer test %s\n", failed ? "FAILED" : "OK");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
