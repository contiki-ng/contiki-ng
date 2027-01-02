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
 *         Test that ICMPv6 errors do not write past a small packet buffer.
 *
 *         The output length assertions catch the original overflow without
 *         needing a sanitizer. When the test is built with AddressSanitizer
 *         (CFLAGS/LDFLAGS += -fsanitize=address), the global redzone also
 *         turns the out-of-bounds write into a hard failure.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-icmp6.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "ICMPv6 error small buffer tests");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
/* A 127-byte IPv6/UDP packet, smaller than UIP_LINK_MTU but larger
 * than the configured 140-byte buffer less the ICMPv6 error headers. */
static void
build_packet(void)
{
  memset(uip_buf, 0, sizeof(uip_buf));

  uip_buf[0] = 0x60;            /* Version, traffic class, flow label */
  uip_buf[4] = 0x00;            /* Payload length 87 */
  uip_buf[5] = 0x57;
  uip_buf[6] = UIP_PROTO_UDP;
  uip_buf[7] = 1;               /* Hop limit 1 */
  uip_buf[8] = 0xfd;            /* Source fd00::1 */
  uip_buf[9] = 0x00;
  uip_buf[23] = 0x01;
  uip_buf[24] = 0xfd;           /* Destination fd00::2 */
  uip_buf[25] = 0x00;
  uip_buf[39] = 0x02;

  uip_len = 127;
  uip_ext_len = 0;
  uip_last_proto = UIP_PROTO_UDP;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(error_fits_buffer, "an ICMPv6 error stays within uip_buf");
UNIT_TEST(error_fits_buffer)
{
  UNIT_TEST_BEGIN();
  UNIT_TEST_ASSERT(UIP_BUFSIZE == 140);
  build_packet();
  uip_icmp6_error_output(ICMP6_DST_UNREACH, 0, 0);
  UNIT_TEST_ASSERT(uip_len == sizeof(uip_buf));
  UNIT_TEST_ASSERT(UIP_IP_BUF->proto == UIP_PROTO_ICMP6);
  UNIT_TEST_ASSERT(uip_buf[UIP_IPH_LEN] == ICMP6_DST_UNREACH);
  UNIT_TEST_ASSERT(uip_buf[48] == 0x60);
  UNIT_TEST_ASSERT(uip_buf[48 + 6] == UIP_PROTO_UDP);
  UNIT_TEST_ASSERT(uip_buf[48 + 23] == 1);

  build_packet();
  uip_len = UIP_IPH_LEN + UIP_UDPH_LEN;
  uip_icmp6_error_output(ICMP6_DST_UNREACH, 0, 0);
  UNIT_TEST_ASSERT(uip_len == 2 * UIP_IPH_LEN + UIP_UDPH_LEN +
                   UIP_ICMPH_LEN + UIP_ICMP6_ERROR_LEN);
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(error_fits_buffer);
  if(!UNIT_TEST_PASSED(error_fits_buffer)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
