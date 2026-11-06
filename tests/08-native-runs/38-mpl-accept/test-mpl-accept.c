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
 *         Unit tests for the MPL engine's handling of received datagrams.
 */

#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uipbuf.h"
#include "net/ipv6/multicast/uip-mcast6.h"
#include "net/ipv6/multicast/mpl.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "MPL accept unit tests");
AUTOSTART_PROCESSES(&run_tests);

/* The Hop-by-Hop header with the MPL option for seed ID type 0. */
#define MPL_HBH_LEN 8
#define UDP_PAYLOAD_LEN 16
/*---------------------------------------------------------------------------*/
/*
 * Build an MPL datagram from fd00::2 to the realm-local all-MPL-forwarders
 * address, which the engine joins. The Hop-by-Hop header names next as
 * the header after it, which is followed by payload_len bytes of payload.
 */
static void
build_mpl_packet(uint8_t seq, uint8_t next, const uint8_t *payload,
                 uint16_t payload_len)
{
  uint8_t *hbh;

  memset(uip_buf, 0, UIP_BUFSIZE);
  UIP_IP_BUF->vtc = 0x60;
  UIP_IP_BUF->ttl = 64;
  UIP_IP_BUF->proto = UIP_PROTO_HBHO;
  uip_ip6addr(&UIP_IP_BUF->srcipaddr, 0xfd00, 0, 0, 0, 0, 0, 0, 2);
  ALL_MPL_FORWARDERS(&UIP_IP_BUF->destipaddr, UIP_MCAST6_SCOPE_REALM_LOCAL);

  hbh = UIP_IP_PAYLOAD(0);
  hbh[0] = next;
  hbh[1] = 0;
  hbh[2] = HBHO_OPT_TYPE_MPL;
  hbh[3] = MPL_OPT_LEN_S0;
  /* S = 0, M = 0, V = 0 */
  hbh[4] = 0;
  hbh[5] = seq;
  hbh[6] = UIP_EXT_HDR_OPT_PADN;
  hbh[7] = 0;

  memcpy(UIP_IP_PAYLOAD(MPL_HBH_LEN), payload, payload_len);
  uip_len = UIP_IPH_LEN + MPL_HBH_LEN + payload_len;
  uipbuf_set_len_field(UIP_IP_BUF, uip_len - UIP_IPH_LEN);
  uip_ext_len = MPL_HBH_LEN;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_not_udp,
                   "a datagram that does not end in UDP is dropped");
UNIT_TEST(test_not_udp)
{
  /*
   * An ICMPv6 header follows the Hop-by-Hop header. Its type byte is 17,
   * which a walk that takes the ICMPv6 header for an extension header
   * reads as a next header of UDP.
   */
  static const uint8_t payload[UDP_PAYLOAD_LEN] = { UIP_PROTO_UDP, 0 };

  UNIT_TEST_BEGIN();

  build_mpl_packet(1, UIP_PROTO_ICMP6, payload, sizeof(payload));
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_DROP);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_ext_hdr_past_end,
                   "an extension header past the datagram is dropped");
UNIT_TEST(test_ext_hdr_past_end)
{
  /*
   * A Destination Options header that declares 255 * 8 + 8 bytes, far
   * more than the datagram holds, and does not name UDP as next.
   */
  static const uint8_t payload[UDP_PAYLOAD_LEN] = { UIP_PROTO_NONE, 255 };

  UNIT_TEST_BEGIN();

  build_mpl_packet(2, UIP_PROTO_DESTO, payload, sizeof(payload));
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_DROP);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_udp, "a datagram that ends in UDP is accepted");
UNIT_TEST(test_udp)
{
  uint8_t payload[UDP_PAYLOAD_LEN];
  struct uip_udp_hdr *udp = (struct uip_udp_hdr *)payload;

  UNIT_TEST_BEGIN();

  memset(payload, 0xab, sizeof(payload));
  udp->srcport = UIP_HTONS(3001);
  udp->destport = UIP_HTONS(3001);
  udp->udplen = UIP_HTONS(sizeof(payload));
  udp->udpchksum = 0;

  build_mpl_packet(3, UIP_PROTO_UDP, payload, sizeof(payload));
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_ACCEPT);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  PROCESS_BEGIN();

  printf("Run unit-test\n");

  UNIT_TEST_RUN(test_not_udp);
  UNIT_TEST_RUN(test_ext_hdr_past_end);
  UNIT_TEST_RUN(test_udp);

  if(!UNIT_TEST_PASSED(test_not_udp) ||
     !UNIT_TEST_PASSED(test_ext_hdr_past_end) ||
     !UNIT_TEST_PASSED(test_udp)) {
    printf("=check-me= FAILED\n");
  }

  printf("=check-me= DONE\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
