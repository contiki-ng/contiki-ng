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
 *         Test SRH insertion with cyclic parents, root destinations and
 *         paths that do not fit in the one-byte SRH length field.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-sr.h"
#include "net/routing/rpl-lite/rpl.h"
#include "net/routing/rpl-lite/rpl-ext-header.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "RPL-Lite SRH parent walk tests");
AUTOSTART_PROCESSES(&test_process);

#define LONG_PATH_NODES 39
/*---------------------------------------------------------------------------*/
static void
build_packet(const uip_ipaddr_t *dest)
{
  memset(uip_buf, 0, sizeof(uip_buf));
  UIP_IP_BUF->vtc = 0x60;
  UIP_IP_BUF->proto = UIP_PROTO_UDP;
  uip_ipaddr_copy(&UIP_IP_BUF->destipaddr, dest);
  uip_len = UIP_IPH_LEN + UIP_UDPH_LEN;
  uip_ext_len = 0;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(parent_walk, "cyclic root parents fail and direct children succeed");
UNIT_TEST(parent_walk)
{
  uip_ipaddr_t child_addr;
  uip_sr_node_t *root;
  uip_sr_node_t *child;

  UNIT_TEST_BEGIN();
  uip_sr_free_all();
  UNIT_TEST_ASSERT(rpl_dag_root_start() == 0);
  uip_ipaddr_copy(&child_addr, &curr_instance.dag.dag_id);
  child_addr.u8[15] ^= 1;
  root = uip_sr_update_node(NULL, &curr_instance.dag.dag_id, NULL,
                            UIP_SR_INFINITE_LIFETIME);
  child = uip_sr_update_node(NULL, &child_addr, &curr_instance.dag.dag_id,
                             UIP_SR_INFINITE_LIFETIME);
  UNIT_TEST_ASSERT(root != NULL && child != NULL);

  /* A direct child still gets a zero-hop SRH. */
  build_packet(&child_addr);
  UNIT_TEST_ASSERT(rpl_ext_header_update() == 1);
  UNIT_TEST_ASSERT(UIP_IP_BUF->proto == UIP_PROTO_ROUTING);
  UNIT_TEST_ASSERT(uip_buf[UIP_IPH_LEN + 3] == 0); /* Segments Left */

  /* A packet to the root itself needs no SRH, even when the root has no
   * parent. */
  UNIT_TEST_ASSERT(root->parent == NULL);
  build_packet(&curr_instance.dag.dag_id);
  UNIT_TEST_ASSERT(rpl_ext_header_update() == 1);
  UNIT_TEST_ASSERT(UIP_IP_BUF->proto == UIP_PROTO_UDP);

  /* Reachability considers the root reachable even if its parent cycles.
   * The insertion path must return without following that cycle. */
  root->parent = child;
  child->parent = child;
  build_packet(&curr_instance.dag.dag_id);
  UNIT_TEST_ASSERT(rpl_ext_header_update() == 1);
  UNIT_TEST_ASSERT(uip_len == UIP_IPH_LEN + UIP_UDPH_LEN);
  UNIT_TEST_ASSERT(UIP_IP_BUF->proto == UIP_PROTO_UDP);

  root->parent = NULL;
  child->parent = root;
  uip_sr_free_all();
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(long_path_rejected, "an SRH longer than the length field is rejected");
UNIT_TEST(long_path_rejected)
{
  uip_ipaddr_t addrs[LONG_PATH_NODES];
  uip_sr_node_t *root;
  int i;

  UNIT_TEST_BEGIN();
  uip_sr_free_all();
  UNIT_TEST_ASSERT(rpl_dag_root_start() == 0);
  root = uip_sr_update_node(NULL, &curr_instance.dag.dag_id, NULL,
                            UIP_SR_INFINITE_LIFETIME);
  UNIT_TEST_ASSERT(root != NULL);

  for(i = 0; i < LONG_PATH_NODES; i++) {
    uip_ipaddr_copy(&addrs[i], &curr_instance.dag.dag_id);
    /* Keep the /64 prefix but make the link identifiers different. */
    addrs[i].u8[8] = (uint8_t)(i + 1);
    UNIT_TEST_ASSERT(uip_sr_update_node(NULL, &addrs[i],
                                        i == 0 ? &curr_instance.dag.dag_id :
                                        &addrs[i - 1],
                                        UIP_SR_INFINITE_LIFETIME) != NULL);
  }

  build_packet(&addrs[LONG_PATH_NODES - 1]);
  UNIT_TEST_ASSERT(rpl_ext_header_update() == 0);
  UNIT_TEST_ASSERT(uip_len == UIP_IPH_LEN + UIP_UDPH_LEN);
  UNIT_TEST_ASSERT(UIP_IP_BUF->proto == UIP_PROTO_UDP);

  uip_sr_free_all();
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(parent_walk);
  UNIT_TEST_RUN(long_path_rejected);
  if(!UNIT_TEST_PASSED(parent_walk) ||
     !UNIT_TEST_PASSED(long_path_rejected)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
