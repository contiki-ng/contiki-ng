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
 *         Test that ND Router Advertisement prefix lengths are validated.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-icmp6.h"
#include "net/ipv6/uip-ds6.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "ND6 prefix length tests");
AUTOSTART_PROCESSES(&test_process);

#define RA_PREFIX_OPTION_OFFSET 1248

/* Host builds do not declare the prefix list in uip-ds6.h, but the
 * implementation is linked. */
extern uip_ds6_prefix_t uip_ds6_prefix_list[];
/*---------------------------------------------------------------------------*/
/* Build a 1280-byte RA with a single Prefix Information option. The
 * option is the last 32 bytes of the packet so an over-long prefix
 * comparison reads past uip_aligned_buf. */
static void
build_ra(uint8_t preflen)
{
  memset(uip_buf, 0, sizeof(uip_buf));

  uip_buf[0] = 0x60;            /* Version, traffic class, flow label */
  uip_buf[4] = 0x04;            /* Payload length 1240 */
  uip_buf[5] = 0xd8;
  uip_buf[6] = UIP_PROTO_ICMP6;
  uip_buf[7] = 255;             /* ND requires hop limit 255 */
  uip_buf[8] = 0xfe;            /* Source fe80::201:1:1:1 */
  uip_buf[9] = 0x80;
  uip_buf[16] = 0x02;
  uip_buf[17] = 0x01;
  uip_buf[18] = 0x00;
  uip_buf[19] = 0x01;
  uip_buf[20] = 0x00;
  uip_buf[21] = 0x01;
  uip_buf[22] = 0x00;
  uip_buf[23] = 0x01;
  uip_buf[24] = 0xff;           /* Destination ff02::1 */
  uip_buf[25] = 0x02;
  uip_buf[39] = 0x01;

  uip_buf[40] = ICMP6_RA;       /* ICMPv6 header and RA body */
  uip_buf[41] = 0;
  uip_buf[44] = 64;             /* Current hop limit */
  uip_buf[46] = 0x07;           /* Router lifetime 1800 */
  uip_buf[47] = 0x08;

  /* Pad with an unknown option so that the prefix
   * option ends exactly at the end of the packet. */
  uip_buf[56] = 253;
  uip_buf[57] = (RA_PREFIX_OPTION_OFFSET - 56) / 8;

  uip_buf[RA_PREFIX_OPTION_OFFSET] = 3;      /* Prefix Information */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 1] = 4;  /* Length 32 bytes */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 2] = preflen;
  uip_buf[RA_PREFIX_OPTION_OFFSET + 3] = 0xc0; /* On-link, autonomous */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 7] = 0xe8; /* Valid lifetime 1000 */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 11] = 0xe8; /* Preferred lifetime 1000 */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 16] = 0xfd; /* Prefix fd00:1234:: */
  uip_buf[RA_PREFIX_OPTION_OFFSET + 17] = 0x00;
  uip_buf[RA_PREFIX_OPTION_OFFSET + 18] = 0x12;
  uip_buf[RA_PREFIX_OPTION_OFFSET + 19] = 0x34;

  uip_len = sizeof(uip_buf);
  uip_ext_len = 0;
}
/*---------------------------------------------------------------------------*/
static int
stored_prefix_len(uint8_t len)
{
  unsigned i;

  for(i = 0; i < UIP_DS6_PREFIX_NB; i++) {
    if(uip_ds6_prefix_list[i].isused &&
       uip_ds6_prefix_list[i].length == len) {
      return 1;
    }
  }
  return 0;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(valid_prefix_stored, "a /128 prefix is accepted");
UNIT_TEST(valid_prefix_stored)
{
  UNIT_TEST_BEGIN();
  build_ra(128);
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_RA, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(stored_prefix_len(128));
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(invalid_prefix_dropped, "a prefix longer than 128 bits is dropped");
UNIT_TEST(invalid_prefix_dropped)
{
  UNIT_TEST_BEGIN();
  build_ra(129);
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_RA, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(!stored_prefix_len(129));
  build_ra(255);
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_RA, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(!stored_prefix_len(255));
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(valid_prefix_stored);
  UNIT_TEST_RUN(invalid_prefix_dropped);
  if(!UNIT_TEST_PASSED(valid_prefix_stored) ||
     !UNIT_TEST_PASSED(invalid_prefix_dropped)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
