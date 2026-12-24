/*
 * Test for RPL lite poisoning when a node loses all its parents.
 *
 * Node 1 is the root. Nodes 2 and 3 each send a UDP packet to the root every
 * 5 s, so node 2 notices when the root goes away. Every node prints its
 * preferred parent every 5 s.
 */
#include "contiki.h"
#include "net/routing/routing.h"
#include "net/routing/rpl-lite/rpl.h"
#include "net/ipv6/simple-udp.h"
#include "sys/node-id.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

#define UDP_PORT 5678

/* Set to 1 to stop node 3 sending, so only node 2 has upward traffic */
#ifndef TEST_NODE3_SILENT
#define TEST_NODE3_SILENT 0
#endif

static struct simple_udp_connection conn;

PROCESS(test_process, "Poison test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
static void
rx(struct simple_udp_connection *c, const uip_ipaddr_t *sender_addr,
   uint16_t sender_port, const uip_ipaddr_t *receiver_addr,
   uint16_t receiver_port, const uint8_t *data, uint16_t datalen)
{
  LOG_INFO("Received from %u\n", sender_addr->u8[15]);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  static uint32_t count;
  uip_ipaddr_t root;
  const uip_ipaddr_t *p;

  PROCESS_BEGIN();

  if(node_id == 1) {
    NETSTACK_ROUTING.root_start();
  }
  simple_udp_register(&conn, UDP_PORT, NULL, UDP_PORT, rx);

  etimer_set(&et, 5 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    etimer_reset(&et);

    if(node_id != 1 && !(TEST_NODE3_SILENT && node_id == 3)
       && NETSTACK_ROUTING.node_is_reachable()
       && NETSTACK_ROUTING.get_root_ipaddr(&root)) {
      count++;
      simple_udp_sendto(&conn, &count, sizeof(count), &root);
    }

    p = curr_instance.dag.preferred_parent != NULL ?
      rpl_neighbor_get_ipaddr(curr_instance.dag.preferred_parent) : NULL;
    LOG_INFO("Status: state %u rank %u parent %u\n",
             curr_instance.dag.state, curr_instance.dag.rank,
             p != NULL ? p->u8[15] : 0);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
