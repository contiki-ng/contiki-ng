/*
 * Copyright (c) 2010, Swedish Institute of Computer Science.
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
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * This file is part of the Contiki operating system.
 *
 */

#include <signal.h>
#include <sys/time.h>
#include <stddef.h>

#include "sys/rtimer.h"
#include "sys/clock.h"
#include "sys/cooja_mt.h"

#include "lib/simEnvChange.h"

#define DEBUG 0
#if DEBUG
#include <stdio.h>
#define PRINTF(...) printf(__VA_ARGS__)
#else
#define PRINTF(...)
#endif

/* COOJA */
int simRtimerPending;
rtimer_clock_t simRtimerNextExpirationTime;
rtimer_clock_t simRtimerCurrentTicks;

#if COOJA_EXACT_BUSYWAIT
/* Cooja reads simRtimerPending and simRtimerNextExpirationTime after each
 * tick and wakes the mote at that time. With exact busy-waits they carry the
 * earlier of the next rtimer and the deadline of a busy-wait in progress; the
 * rtimer itself is kept here. */
static int rt_pending;
static rtimer_clock_t rt_next;
static int bw_active;
static rtimer_clock_t bw_deadline;

static void
export_wakeup(void)
{
  if(bw_active && RTIMER_CLOCK_LT(simRtimerCurrentTicks, bw_deadline)
     && (!rt_pending || RTIMER_CLOCK_LT(bw_deadline, rt_next))) {
    simRtimerNextExpirationTime = bw_deadline;
    simRtimerPending = 1;
  } else {
    simRtimerNextExpirationTime = rt_next;
    simRtimerPending = rt_pending;
  }
}
/*---------------------------------------------------------------------------*/
void
cooja_busywait_yield(rtimer_clock_t deadline)
{
  /* Waits nest: the process thread runs only while the rtimer thread is not
   * itself in a busy-wait, so the outer wait is restored on return. */
  int prev_active = bw_active;
  rtimer_clock_t prev_deadline = bw_deadline;

  if(!bw_active || RTIMER_CLOCK_LT(deadline, bw_deadline)) {
    bw_deadline = deadline;
  }
  bw_active = 1;
  export_wakeup();
  cooja_mt_yield();
  bw_active = prev_active;
  bw_deadline = prev_deadline;
  export_wakeup();
}
#define RT_PENDING rt_pending
#define RT_NEXT    rt_next
#define RT_EXPORT() export_wakeup()
#else
#define RT_PENDING simRtimerPending
#define RT_NEXT    simRtimerNextExpirationTime
#define RT_EXPORT()
#endif

/*---------------------------------------------------------------------------*/
void
rtimer_arch_init(void)
{
  RT_NEXT = 0;
  RT_PENDING = 0;
  RT_EXPORT();
}
/*---------------------------------------------------------------------------*/
void
rtimer_arch_schedule(rtimer_clock_t t)
{
  RT_NEXT = t;
  RT_PENDING = 1;
  RT_EXPORT();
}
/*---------------------------------------------------------------------------*/
rtimer_clock_t
rtimer_arch_next(void)
{
  return RT_NEXT;
}
/*---------------------------------------------------------------------------*/
int
rtimer_arch_pending(void)
{
  return RT_PENDING;
}
/*---------------------------------------------------------------------------*/
int
rtimer_arch_check(void)
{
  if (simRtimerCurrentTicks == RT_NEXT) {
    /* Execute rtimer */
    RT_PENDING = 0;
    RT_EXPORT();
    rtimer_run_next();
    return 1;
  }
  return 0;
}
/*---------------------------------------------------------------------------*/
rtimer_clock_t
rtimer_arch_now(void)
{
  return simRtimerCurrentTicks;
}
/*---------------------------------------------------------------------------*/
