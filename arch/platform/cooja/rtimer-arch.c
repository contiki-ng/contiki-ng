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
#include <stdbool.h>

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

/* Set while an rtimer callback runs. */
static bool in_rtimer_callback;

/*---------------------------------------------------------------------------*/
void
rtimer_arch_init(void)
{
  simRtimerNextExpirationTime = 0;
  simRtimerPending = 0;
}
/*---------------------------------------------------------------------------*/
void
rtimer_arch_schedule(rtimer_clock_t t)
{
  /*
   * Cooja would move the mote's clock back to a wake-up time that has
   * already passed, so run a late rtimer now instead.
   */
  if(RTIMER_CLOCK_LT(t, simRtimerCurrentTicks)) {
    t = simRtimerCurrentTicks;
  }
  simRtimerNextExpirationTime = t;
  simRtimerPending = 1;
}
/*---------------------------------------------------------------------------*/
void
rtimer_arch_busywait_yield(void)
{
  /*
   * An rtimer that falls due during a busy-wait in an rtimer callback
   * cannot run before the callback returns. Hide it from Cooja until
   * then: Cooja would otherwise keep waking the mote at that time, and
   * simulated time would stop.
   */
  if(in_rtimer_callback && simRtimerPending &&
     !RTIMER_CLOCK_LT(simRtimerCurrentTicks, simRtimerNextExpirationTime)) {
    simRtimerPending = 0;
    cooja_mt_yield();
    simRtimerPending = 1;
  } else {
    cooja_mt_yield();
  }
}
/*---------------------------------------------------------------------------*/
rtimer_clock_t
rtimer_arch_next(void)
{
  return simRtimerNextExpirationTime;
}
/*---------------------------------------------------------------------------*/
int
rtimer_arch_pending(void)
{
  return simRtimerPending;
}
/*---------------------------------------------------------------------------*/
int
rtimer_arch_check(void)
{
  if (simRtimerCurrentTicks == simRtimerNextExpirationTime) {
    /* Execute rtimer */
    simRtimerPending = 0;
    in_rtimer_callback = true;
    rtimer_run_next();
    in_rtimer_callback = false;
    if(simRtimerPending &&
       RTIMER_CLOCK_LT(simRtimerNextExpirationTime, simRtimerCurrentTicks)) {
      /* The next rtimer fell due while the callback busy-waited. */
      simRtimerNextExpirationTime = simRtimerCurrentTicks;
    }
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

