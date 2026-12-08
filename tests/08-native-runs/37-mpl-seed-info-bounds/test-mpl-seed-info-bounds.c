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
 *         Test that MPL seed-info parsing is bounded by the control payload.
 *
 *         A rejected control message must not create a domain. The tests
 *         check the link-local control address of the claimed domain: it is
 *         only registered when the message passes the seed-info validation.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-ds6.h"
#include "net/ipv6/uip-icmp6.h"
#include "net/ipv6/multicast/uip-mcast6.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "MPL seed-info bounds tests");
AUTOSTART_PROCESSES(&test_process);

#define MPL_CONTROL_LEN sizeof(uip_buf)
/*---------------------------------------------------------------------------*/
/* Add the data address that a control message to ff02::last belongs to. */
static void
add_data_address(uint8_t last)
{
  uip_ip6addr_t addr;

  uip_ip6addr(&addr, 0xff03, 0, 0, 0, 0, 0, 0, last);
  uip_ds6_maddr_add(&addr);
}
/*---------------------------------------------------------------------------*/
/* The link-local control address is registered only after a control
 * message has been accepted and its domain allocated. */
static int
control_address_present(uint8_t last)
{
  uip_ip6addr_t addr;

  uip_ip6addr(&addr, 0xff02, 0, 0, 0, 0, 0, 0, last);
  return uip_ds6_maddr_lookup(&addr) != NULL;
}
/*---------------------------------------------------------------------------*/
/* Build a 1280-byte MPL control message to ff02::last. */
static void
build_control(uint8_t last)
{
  memset(uip_buf, 0, sizeof(uip_buf));

  uip_buf[0] = 0x60;            /* Version, traffic class, flow label */
  uip_buf[4] = 0x04;            /* Payload length 1240 */
  uip_buf[5] = 0xd8;
  uip_buf[6] = UIP_PROTO_ICMP6;
  uip_buf[7] = 255;             /* MPL requires hop limit 255 */
  uip_buf[8] = 0xfe;            /* Source fe80::1 */
  uip_buf[9] = 0x80;
  uip_buf[23] = 0x01;
  uip_buf[24] = 0xff;           /* Destination ff02::last */
  uip_buf[25] = 0x02;
  uip_buf[39] = last;
  uip_buf[40] = ICMP6_MPL;
  uip_buf[41] = 0;

  uip_len = MPL_CONTROL_LEN;
  uip_ext_len = 0;
}
/*---------------------------------------------------------------------------*/
/* Inject an MPL data message so that a seed with one buffered message is
 * known locally. The seed ID is the source address (S=0). */
static void
build_data_message(void)
{
  memset(uip_buf, 0, sizeof(uip_buf));

  uip_buf[0] = 0x60;
  uip_buf[4] = 0x00;            /* Payload length 16 */
  uip_buf[5] = 0x10;
  uip_buf[6] = UIP_PROTO_HBHO;
  uip_buf[7] = 64;
  uip_buf[8] = 0xfd;            /* Source fd00::1234 */
  uip_buf[22] = 0x12;
  uip_buf[23] = 0x34;
  uip_buf[24] = 0xff;           /* Destination ff03::1 */
  uip_buf[25] = 0x03;
  uip_buf[39] = 0x01;

  uip_buf[40] = UIP_PROTO_UDP;  /* Hop-by-hop next header */
  uip_buf[41] = 0;
  uip_buf[42] = 0x6d;           /* MPL option */
  uip_buf[43] = 2;
  uip_buf[44] = 0;              /* S=0, V=0 */
  uip_buf[45] = 10;             /* Sequence number */

  uip_buf[48] = 0x12;           /* UDP header */
  uip_buf[49] = 0x34;
  uip_buf[50] = 0x56;
  uip_buf[51] = 0x78;
  uip_buf[52] = 0x00;
  uip_buf[53] = 0x08;

  uip_len = 56;
  uip_ext_len = 8;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(truncated_record_dropped, "a truncated seed-info record is dropped");
UNIT_TEST(truncated_record_dropped)
{
  UNIT_TEST_BEGIN();

  /* A record announcing S=3 without room for the 16-byte seed ID. */
  add_data_address(0xfd);
  build_control(0xfd);
  uip_buf[1278] = 0;            /* min-seqno */
  uip_buf[1279] = 0x03;         /* bm-len 0, S=3 */
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_MPL, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(uip_len == 0);
  UNIT_TEST_ASSERT(!control_address_present(0xfd));

  /* A one-byte record header at the end of the payload. */
  add_data_address(0xfb);
  build_control(0xfb);
  uip_len--;
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_MPL, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(uip_len == 0);
  UNIT_TEST_ASSERT(!control_address_present(0xfb));

  /* An S=0 record announcing a bitmap byte that is not present. */
  add_data_address(0xfa);
  build_control(0xfa);
  uip_buf[1279] = 4;            /* S=0, one bitmap byte missing */
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_MPL, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(uip_len == 0);
  UNIT_TEST_ASSERT(!control_address_present(0xfa));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(s2_record_accepted, "a ten-byte S=2 record is accepted");
UNIT_TEST(s2_record_accepted)
{
  UNIT_TEST_BEGIN();

  add_data_address(0xf8);
  build_control(0xf8);
  /* Put a complete S=2 record at the very end of the payload. The record
   * is ten bytes on the wire, not the 16 bytes of the aligned C struct. */
  memset(uip_buf + 1270, 0, 10);
  uip_buf[1271] = 2;            /* bm-len 0, S=2 */
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_MPL, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(uip_len == 0);
  UNIT_TEST_ASSERT(control_address_present(0xf8));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(empty_bitmap_no_overlap, "an empty bitmap with no overlap is bounded");
UNIT_TEST(empty_bitmap_no_overlap)
{
  uint8_t ret;

  UNIT_TEST_BEGIN();

  add_data_address(0x01);
  build_data_message();
  ret = UIP_MCAST6.in();
  UNIT_TEST_ASSERT(ret == UIP_MCAST6_ACCEPT);

  /* One S=0 record with a zero-length bitmap. The local message has
   * sequence 10 while the remote announces min-seqno 0, so the sets do
   * not overlap. The remote bitmap is empty. Use the same source address
   * as the data message so that its seed is the one announced here. */
  build_control(0x01);
  uip_buf[4] = 0x00;            /* Payload length 2 */
  uip_buf[5] = 0x02;
  uip_buf[8] = 0xfd;            /* Source fd00::1234 */
  uip_buf[9] = 0x00;
  uip_buf[22] = 0x12;
  uip_buf[23] = 0x34;
  uip_buf[44] = 0;              /* min-seqno */
  uip_buf[45] = 0;              /* bm-len 0, S=0 */
  uip_len = 46;
  UNIT_TEST_ASSERT(uip_icmp6_input(ICMP6_MPL, 0) == UIP_ICMP6_INPUT_SUCCESS);
  UNIT_TEST_ASSERT(uip_len == 0);

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(truncated_record_dropped);
  UNIT_TEST_RUN(s2_record_accepted);
  UNIT_TEST_RUN(empty_bitmap_no_overlap);
  if(!UNIT_TEST_PASSED(truncated_record_dropped) ||
     !UNIT_TEST_PASSED(s2_record_accepted) ||
     !UNIT_TEST_PASSED(empty_bitmap_no_overlap)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
