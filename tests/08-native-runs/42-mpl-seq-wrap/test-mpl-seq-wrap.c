/*
 * Copyright (c) 2026, Matt Van Horn.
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
 *         Unit tests for the MPL engine's handling of sequence numbers
 *         that wrap from 255 to 0.
 */

#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uipbuf.h"
#include "net/ipv6/multicast/uip-mcast6.h"
#include "net/ipv6/multicast/mpl.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "MPL sequence wrap unit tests");
AUTOSTART_PROCESSES(&run_tests);

/* The Hop-by-Hop header with the MPL option for seed ID type 0. */
#define MPL_HBH_LEN 8
#define UDP_PAYLOAD_LEN 16
/*---------------------------------------------------------------------------*/
/*
 * Pass an MPL datagram with sequence number seq from the seed fd00::2 to
 * the realm-local all-MPL-forwarders address, which the engine joins, and
 * return the engine's verdict.
 */
static uint8_t
mpl_in(uint8_t seq)
{
  uint8_t *hbh;
  struct uip_udp_hdr *udp;

  memset(uip_buf, 0, UIP_BUFSIZE);
  UIP_IP_BUF->vtc = 0x60;
  UIP_IP_BUF->ttl = 64;
  UIP_IP_BUF->proto = UIP_PROTO_HBHO;
  uip_ip6addr(&UIP_IP_BUF->srcipaddr, 0xfd00, 0, 0, 0, 0, 0, 0, 2);
  ALL_MPL_FORWARDERS(&UIP_IP_BUF->destipaddr, UIP_MCAST6_SCOPE_REALM_LOCAL);

  hbh = UIP_IP_PAYLOAD(0);
  hbh[0] = UIP_PROTO_UDP;
  hbh[1] = 0;
  hbh[2] = HBHO_OPT_TYPE_MPL;
  hbh[3] = MPL_OPT_LEN_S0;
  /* S = 0, M = 0, V = 0 */
  hbh[4] = 0;
  hbh[5] = seq;
  hbh[6] = UIP_EXT_HDR_OPT_PADN;
  hbh[7] = 0;

  udp = (struct uip_udp_hdr *)UIP_IP_PAYLOAD(MPL_HBH_LEN);
  udp->srcport = UIP_HTONS(3001);
  udp->destport = UIP_HTONS(3001);
  udp->udplen = UIP_HTONS(UDP_PAYLOAD_LEN);

  uip_len = UIP_IPH_LEN + MPL_HBH_LEN + UDP_PAYLOAD_LEN;
  uipbuf_set_len_field(UIP_IP_BUF, uip_len - UIP_IPH_LEN);
  uip_ext_len = MPL_HBH_LEN;

  return UIP_MCAST6.in();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_wrap,
                   "sequence numbers after 255 are newer than 255");
UNIT_TEST(test_wrap)
{
  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(mpl_in(253) == UIP_MCAST6_ACCEPT);
  UNIT_TEST_ASSERT(mpl_in(254) == UIP_MCAST6_ACCEPT);
  UNIT_TEST_ASSERT(mpl_in(255) == UIP_MCAST6_ACCEPT);
  UNIT_TEST_ASSERT(mpl_in(0) == UIP_MCAST6_ACCEPT);
  UNIT_TEST_ASSERT(mpl_in(1) == UIP_MCAST6_ACCEPT);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_old_and_seen,
                   "older and already seen sequence numbers are dropped");
UNIT_TEST(test_old_and_seen)
{
  UNIT_TEST_BEGIN();

  /* The seed's smallest buffered sequence number is 253. */
  UNIT_TEST_ASSERT(mpl_in(252) == UIP_MCAST6_DROP);
  UNIT_TEST_ASSERT(mpl_in(200) == UIP_MCAST6_DROP);
  UNIT_TEST_ASSERT(mpl_in(255) == UIP_MCAST6_DROP);
  UNIT_TEST_ASSERT(mpl_in(0) == UIP_MCAST6_DROP);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  UNIT_TEST_RUN(test_wrap);
  UNIT_TEST_RUN(test_old_and_seen);

  if(!UNIT_TEST_PASSED(test_wrap) ||
     !UNIT_TEST_PASSED(test_old_and_seen)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
