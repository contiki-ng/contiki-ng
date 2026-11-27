/*
 * Test for the no-path DAO when a RPL lite node leaves the network.
 *
 * Node 1 is the root and prints how many nodes it has in its source routing
 * table every 5 s. Node 2 joins, then leaves through the routing API at
 * 120 s. It stays away for the leaving delay (5 minutes), so any route the
 * root still has to it in that time is stale.
 */
#include "contiki.h"
#include "net/routing/routing.h"
#include "net/ipv6/uip-sr.h"
#include "sys/node-id.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

PROCESS(test_process, "Leave test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  static int left;

  PROCESS_BEGIN();

  if(node_id == 1) {
    NETSTACK_ROUTING.root_start();
  }

  etimer_set(&et, 5 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    etimer_reset(&et);

    if(node_id == 1) {
      LOG_INFO("Routes: %d\n", uip_sr_num_nodes());
    } else if(!left && clock_seconds() >= 120) {
      LOG_INFO("Leaving, reachable %d\n", NETSTACK_ROUTING.node_is_reachable());
      NETSTACK_ROUTING.leave_network();
      left = 1;
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
