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
 *         Unit tests for the 6LoWPAN reassembly timeout.
 */

#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/sicslowpan.h"
#include "net/ipv6/uip.h"
#include "net/netstack.h"
#include "net/packetbuf.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "6LoWPAN reassembly timeout unit tests");
AUTOSTART_PROCESSES(&run_tests);

#define FRAG_SIZE 56

static linkaddr_t sender = { { 0x00, 0x12, 0x4b, 0x00, 0x00, 0x00, 0x00, 0x01 } };
static linkaddr_t receiver = { { 0x00, 0x12, 0x4b, 0x00, 0x00, 0x00, 0x00, 0x02 } };

static int delivered;
static uint16_t delivered_len;
/*---------------------------------------------------------------------------*/
static void
sniffer_input(void)
{
  delivered++;
  delivered_len = uip_len;
}
/*---------------------------------------------------------------------------*/
static struct netstack_sniffer sniffer = {
  NULL,
  sniffer_input,
  NULL
};
/*---------------------------------------------------------------------------*/
static void
send_frag1(uint16_t tag)
{
  uint8_t *p;
  uint8_t *ip;

  packetbuf_clear();
  packetbuf_set_addr(PACKETBUF_ADDR_SENDER, &sender);
  packetbuf_set_addr(PACKETBUF_ADDR_RECEIVER, &receiver);
  p = packetbuf_dataptr();

  p[0] = SICSLOWPAN_DISPATCH_FRAG1 | (FRAG_SIZE >> 8);
  p[1] = FRAG_SIZE & 0xff;
  p[2] = tag >> 8;
  p[3] = tag & 0xff;
  /* IPHC: flow and traffic class elided, TTL 64, 128-bit addresses. */
  p[4] = SICSLOWPAN_DISPATCH_IPHC | SICSLOWPAN_IPHC_FL_C |
         SICSLOWPAN_IPHC_TC_C | SICSLOWPAN_IPHC_TTL_64;
  p[5] = 0;
  p[6] = UIP_PROTO_NONE;
  ip = &p[7];
  memset(ip, 0, 32);
  ip[0] = 0xfd;
  ip[15] = 0x01;
  ip[16] = 0xfd;
  ip[31] = 0x02;

  memset(ip + 32, 0xa0, 8);
  packetbuf_set_datalen(7 + 32 + 8);
  sicslowpan_driver.input();
}
/*---------------------------------------------------------------------------*/
static void
send_fragn(uint16_t tag, uint8_t offset)
{
  uint8_t *p;

  packetbuf_clear();
  packetbuf_set_addr(PACKETBUF_ADDR_SENDER, &sender);
  packetbuf_set_addr(PACKETBUF_ADDR_RECEIVER, &receiver);
  p = packetbuf_dataptr();

  p[0] = SICSLOWPAN_DISPATCH_FRAGN | (FRAG_SIZE >> 8);
  p[1] = FRAG_SIZE & 0xff;
  p[2] = tag >> 8;
  p[3] = tag & 0xff;
  p[4] = offset;

  memset(p + 5, 0xb0, 8);
  packetbuf_set_datalen(5 + 8);
  sicslowpan_driver.input();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_reassembly_timeout,
                   "A reassembly context stays alive for SICSLOWPAN_REASS_MAXAGE");
UNIT_TEST(test_reassembly_timeout)
{
  UNIT_TEST_BEGIN();
  UNIT_TEST_ASSERT(delivered == 1);
  UNIT_TEST_ASSERT(delivered_len == FRAG_SIZE);
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  static struct etimer wait;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  netstack_sniffer_add(&sniffer);
  delivered = 0;

  /* Fill both reassembly contexts. */
  send_frag1(1);
  send_frag1(2);

  /*
   * Wait for 200 ms. The old timeout expired after 62 ms with MAXAGE=1,
   * while the configured one second timeout keeps the contexts alive.
   */
  etimer_set(&wait, CLOCK_SECOND / 5);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_TIMER && etimer_expired(&wait));

  /* This must not be able to free context 1 while both are still valid. */
  send_frag1(3);
  send_fragn(1, 6);

  UNIT_TEST_RUN(test_reassembly_timeout);

  if(!UNIT_TEST_PASSED(test_reassembly_timeout)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
