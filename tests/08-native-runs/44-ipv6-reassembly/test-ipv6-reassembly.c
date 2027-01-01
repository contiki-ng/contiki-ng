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
 *         Unit tests for IPv6 fragment reassembly.
 */

#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-ds6.h"
#include "net/ipv6/uip-icmp6.h"
#include "net/ipv6/uipbuf.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "IPv6 reassembly unit tests");
AUTOSTART_PROCESSES(&run_tests);

#define FRAG_ID 0x12345678
#define PAYLOAD_LEN 32

static uip_ipaddr_t peer_addr;
static uip_ipaddr_t node_addr;
static uint8_t payload[PAYLOAD_LEN];
/*---------------------------------------------------------------------------*/
/* Compute the checksum of the ICMPv6 echo request carried by the payload. */
static void
prepare_payload(void)
{
  int i;

  for(i = 0; i < PAYLOAD_LEN; i++) {
    payload[i] = i;
  }
  payload[0] = ICMP6_ECHO_REQUEST;
  payload[1] = 0;
  payload[2] = 0;
  payload[3] = 0;
  payload[4] = 0x12;
  payload[5] = 0x34;
  payload[6] = 0x00;
  payload[7] = 0x01;

  memset(uip_buf, 0, UIP_IPH_LEN + PAYLOAD_LEN);
  UIP_IP_BUF->vtc = 0x60;
  UIP_IP_BUF->proto = UIP_PROTO_ICMP6;
  UIP_IP_BUF->ttl = 64;
  uipbuf_set_len_field(UIP_IP_BUF, PAYLOAD_LEN);
  uip_ipaddr_copy(&UIP_IP_BUF->srcipaddr, &peer_addr);
  uip_ipaddr_copy(&UIP_IP_BUF->destipaddr, &node_addr);
  memcpy(UIP_IP_PAYLOAD(0), payload, PAYLOAD_LEN);

  uip_len = UIP_IPH_LEN + PAYLOAD_LEN;
  uip_ext_len = 0;
  UIP_ICMP_BUF->icmpchksum = 0;
  UIP_ICMP_BUF->icmpchksum = ~uip_icmp6chksum();
  memcpy(payload, UIP_IP_PAYLOAD(0), PAYLOAD_LEN);
}
/*---------------------------------------------------------------------------*/
/* Pass one IPv6 fragment with a slice of the ICMPv6 payload to uIP. */
static void
input_fragment(uint16_t offset, uint16_t len, bool more, bool with_hbh)
{
  uint8_t *p;
  struct uip_hbho_hdr *hbh;
  struct uip_frag_hdr *frag;
  uint16_t ext_len = with_hbh ? 8 : 0;

  memset(uip_buf, 0, UIP_IPH_LEN + ext_len + UIP_FRAGH_LEN + len);
  UIP_IP_BUF->vtc = 0x60;
  UIP_IP_BUF->proto = with_hbh ? UIP_PROTO_HBHO : UIP_PROTO_FRAG;
  UIP_IP_BUF->ttl = 64;
  uipbuf_set_len_field(UIP_IP_BUF, ext_len + UIP_FRAGH_LEN + len);
  uip_ipaddr_copy(&UIP_IP_BUF->srcipaddr, &peer_addr);
  uip_ipaddr_copy(&UIP_IP_BUF->destipaddr, &node_addr);

  p = UIP_IP_PAYLOAD(0);
  if(with_hbh) {
    hbh = (struct uip_hbho_hdr *)p;
    hbh->next = UIP_PROTO_FRAG;
    hbh->len = 0;
    /* Six PAD1 options. */
    memset(p + 2, 0, 6);
    p += 8;
  }

  frag = (struct uip_frag_hdr *)p;
  frag->next = UIP_PROTO_ICMP6;
  frag->res = 0;
  frag->offsetresmore = UIP_HTONS(offset | (more ? 1 : 0));
  frag->id = UIP_HTONL(FRAG_ID);

  memcpy((uint8_t *)frag + UIP_FRAGH_LEN, payload + offset, len);
  uip_len = UIP_IPH_LEN + ext_len + UIP_FRAGH_LEN + len;

  uip_input();
}
/*---------------------------------------------------------------------------*/
static bool
reply_matches(void)
{
  return uip_len == UIP_IPH_LEN + PAYLOAD_LEN &&
         UIP_IP_BUF->vtc == 0x60 &&
         UIP_IP_BUF->proto == UIP_PROTO_ICMP6 &&
         uipbuf_get_len_field(UIP_IP_BUF) == PAYLOAD_LEN &&
         uip_ipaddr_cmp(&UIP_IP_BUF->destipaddr, &peer_addr) &&
         uip_ipaddr_cmp(&UIP_IP_BUF->srcipaddr, &node_addr) &&
         memcmp(UIP_ICMP_PAYLOAD, payload + UIP_ICMPH_LEN,
                PAYLOAD_LEN - UIP_ICMPH_LEN) == 0 &&
         UIP_ICMP_BUF->type == ICMP6_ECHO_REPLY &&
         UIP_ICMP_BUF->icode == 0 &&
         uip_icmp6chksum() == 0xffff;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_two_fragments,
                   "An echo request split into two fragments is reassembled");
UNIT_TEST(test_two_fragments)
{
  UNIT_TEST_BEGIN();

  prepare_payload();

  input_fragment(0, PAYLOAD_LEN / 2, true, false);
  UNIT_TEST_ASSERT(uip_len == 0);

  input_fragment(PAYLOAD_LEN / 2, PAYLOAD_LEN / 2, false, false);
  UNIT_TEST_ASSERT(reply_matches());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_out_of_order,
                   "Fragments that arrive out of order are reassembled");
UNIT_TEST(test_out_of_order)
{
  UNIT_TEST_BEGIN();

  prepare_payload();

  input_fragment(PAYLOAD_LEN / 2, PAYLOAD_LEN / 2, false, false);
  UNIT_TEST_ASSERT(uip_len == 0);

  input_fragment(0, PAYLOAD_LEN / 2, true, false);
  UNIT_TEST_ASSERT(reply_matches());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_unfragmentable_header,
                   "Fragments with an unfragmentable header are reassembled");
UNIT_TEST(test_unfragmentable_header)
{
  UNIT_TEST_BEGIN();

  prepare_payload();

  input_fragment(0, PAYLOAD_LEN / 2, true, true);
  UNIT_TEST_ASSERT(uip_len == 0);

  input_fragment(PAYLOAD_LEN / 2, PAYLOAD_LEN / 2, false, true);
  UNIT_TEST_ASSERT(reply_matches());

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  uip_ds6_addr_t *lladdr;

  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  lladdr = uip_ds6_get_link_local(-1);
  if(lladdr == NULL) {
    printf("=check-me= FAILED: no link-local address\n");
    PROCESS_EXIT();
  }
  uip_ipaddr_copy(&node_addr, &lladdr->ipaddr);
  uip_ip6addr(&peer_addr, 0xfe80, 0, 0, 0, 0, 0, 0, 2);

  UNIT_TEST_RUN(test_two_fragments);
  UNIT_TEST_RUN(test_out_of_order);
  UNIT_TEST_RUN(test_unfragmentable_header);

  if(!UNIT_TEST_PASSED(test_two_fragments)
     || !UNIT_TEST_PASSED(test_out_of_order)
     || !UNIT_TEST_PASSED(test_unfragmentable_header)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
