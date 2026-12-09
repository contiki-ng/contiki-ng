/*
 * Copyright (c) 2026, zeetee1235.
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
 *         Test that MPL accept() rejects data messages that are not
 *         followed by a complete UDP header.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/multicast/uip-mcast6.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "MPL accept extension header tests");
AUTOSTART_PROCESSES(&test_process);

/* IPv6, an MPL hop-by-hop option, and a TCP header instead of UDP. */
static const uint8_t tcp_packet[] = {
  0x60, 0x30, 0x30, 0x30, 0x00, 0x22, 0x00, 0x30,
  0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  0xff, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfc,
  0x06, 0x00, 0x6d, 0x02, 0x00, 0x30, 0x30, 0x00,
  0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  0x30, 0x30
};
/*---------------------------------------------------------------------------*/
static uint8_t
inject(const uint8_t *packet, size_t len, uint16_t ext_len)
{
  memset(uip_buf, 0, sizeof(uip_buf));
  memcpy(uip_buf, packet, len);
  uip_len = (uint16_t)len;
  uip_ext_len = ext_len;
  return UIP_MCAST6.in();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(accept_rejects_tcp, "MPL data with a TCP next header is dropped");
UNIT_TEST(accept_rejects_tcp)
{
  UNIT_TEST_BEGIN();
  UNIT_TEST_ASSERT(inject(tcp_packet, sizeof(tcp_packet), 8) == UIP_MCAST6_DROP);
  /* A UDP header must fit completely after the hop-by-hop header. */
  inject(tcp_packet, 48 + UIP_UDPH_LEN - 1, 8);
  uip_buf[40] = UIP_PROTO_UDP;
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_DROP);

  /* Reject an extension header that extends beyond the packet. */
  inject(tcp_packet, sizeof(tcp_packet), 8);
  uip_buf[40] = UIP_PROTO_DESTO;
  uip_buf[48] = UIP_PROTO_UDP;
  uip_buf[49] = 255;
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_DROP);

  /* A complete UDP header still reaches the normal acceptance path. */
  inject(tcp_packet, 48 + UIP_UDPH_LEN, 8);
  uip_buf[40] = UIP_PROTO_UDP;
  UNIT_TEST_ASSERT(UIP_MCAST6.in() == UIP_MCAST6_ACCEPT);
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(accept_rejects_tcp);
  if(!UNIT_TEST_PASSED(accept_rejects_tcp)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
