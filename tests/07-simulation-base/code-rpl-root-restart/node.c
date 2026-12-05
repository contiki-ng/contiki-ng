/*
 * Test for restarting a RPL lite root after it left the network.
 *
 * Node 1 starts as root, leaves through the routing API at 60 s, and calls
 * root_start() again at 120 s, after it has left (30 s leaving delay).
 * Node 2 reports whether it is reachable every 5 s.
 */
#include "contiki.h"
#include "net/routing/routing.h"
#include "sys/node-id.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

PROCESS(test_process, "Root restart test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  static int step;

  PROCESS_BEGIN();

  if(node_id == 1) {
    LOG_INFO("root_start returned %d\n", NETSTACK_ROUTING.root_start());
  }

  etimer_set(&et, 5 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    etimer_reset(&et);

    if(node_id == 1) {
      if(step == 0 && clock_seconds() >= 60) {
        LOG_INFO("Leaving\n");
        NETSTACK_ROUTING.leave_network();
        step = 1;
      } else if(step == 1 && clock_seconds() >= 120) {
        LOG_INFO("Joined %d, restarting\n", NETSTACK_ROUTING.node_has_joined());
        LOG_INFO("root_start returned %d\n", NETSTACK_ROUTING.root_start());
        step = 2;
      }
      LOG_INFO("Root status: is root %d\n", NETSTACK_ROUTING.node_is_root());
    } else {
      LOG_INFO("Reachable %d\n", NETSTACK_ROUTING.node_is_reachable());
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
