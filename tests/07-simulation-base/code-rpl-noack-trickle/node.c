/*
 * Test for the RPL lite DIO timer when DAO-ACK is off.
 *
 * Node 1 is the root and node 2 is its only child. Nothing else happens, so
 * node 2 has no reason to reset its DIO timer after it has joined.
 */
#include "contiki.h"
#include "net/routing/routing.h"
#include "sys/node-id.h"

PROCESS(test_process, "DAO refresh test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();

  if(node_id == 1) {
    NETSTACK_ROUTING.root_start();
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
