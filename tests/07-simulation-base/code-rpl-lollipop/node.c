/*
 * Test for the RPL lollipop counter compare (RFC 6550, Section 7.2).
 *
 * Node 1 is the root. It runs TEST_REPAIRS global repairs, one every 10 s,
 * which moves the DAG version out of the linear region (240-255) into the
 * circular region. The other nodes follow each step.
 * At TEST_RESTART_AT it leaves the DAG and starts again as root. This resets
 * its version to RPL_LOLLIPOP_INIT (240), as a reboot would. Leaving removes
 * the root's global address, and rpl_dag_root_start() adds it only once per
 * boot, so the test adds it back first.
 *
 * By RFC 6550, 240 is then greater than the old version, as 256 + 4 - 240 is
 * more than the sequence window (16). So the other nodes
 * should move to the root's new version. Every node prints its version every
 * 10 s so the test script can check this.
 */
#include "contiki.h"
#include "net/routing/routing.h"
#include "net/routing/rpl-lite/rpl.h"
#include "net/ipv6/uip-ds6.h"
#include "sys/node-id.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

PROCESS(test_process, "Lollipop test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  static unsigned seconds;
  uip_ipaddr_t addr;

  PROCESS_BEGIN();

  if(node_id == 1) {
    NETSTACK_ROUTING.root_start();
  }

  etimer_set(&et, 10 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    etimer_reset(&et);
    seconds += 10;

    if(node_id == 1 && seconds >= 20 && seconds < 20 + 10 * TEST_REPAIRS) {
      rpl_global_repair("test");
    }
    if(node_id == 1 && seconds == TEST_RESTART_AT) {
      LOG_INFO("Restarting root\n");
      rpl_dag_leave();
      uip_ip6addr_copy(&addr, uip_ds6_default_prefix());
      uip_ds6_set_addr_iid(&addr, &uip_lladdr);
      uip_ds6_addr_add(&addr, 0, ADDR_AUTOCONF);
      NETSTACK_ROUTING.root_start();
    }

    LOG_INFO("Status: joined %u version %u rank %u\n",
             curr_instance.used, curr_instance.dag.version,
             curr_instance.dag.rank);
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
