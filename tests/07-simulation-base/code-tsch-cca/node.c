/*
 * Test for the radio state after a TSCH CCA failure.
 *
 * Node 1 is the TSCH coordinator. Node 2 joins and sends a broadcast every
 * 250 ms. Node 3 (jammer.c) keeps the channel busy half of the time, so
 * many of node 2's frames fail CCA and are sent again later. Every 10 s
 * node 2 prints how long its radio listened in that period, and how many
 * CCA failures it had.
 *
 * With TSCH_RADIO_ON_DURING_TIMESLOT 0 the Tx slot turns the radio on for
 * CCA. When CCA fails, the radio should be off again by the end of the slot.
 */
#include "contiki.h"
#include "net/mac/tsch/tsch.h"
#include "net/packetbuf.h"
#include "net/netstack.h"
#include "sys/energest.h"
#include "net/linkaddr.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

static unsigned sent_ok, sent_collision, sent_other, cca_busy;

PROCESS(test_process, "CCA test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
static void
sent(void *ptr, int status, int transmissions)
{
  /* A broadcast gets no ACK, so every transmission before the last one,
     and the last one of a failed packet, was a CCA failure */
  cca_busy += (status == MAC_TX_OK) ? transmissions - 1 : transmissions;
  if(status == MAC_TX_OK) {
    sent_ok++;
  } else if(status == MAC_TX_COLLISION) {
    sent_collision++;
  } else {
    sent_other++;
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer send_timer, report_timer;
  static uint64_t last_listen, last_total;
  uint64_t listen, total;
  static uint8_t payload[20];

  PROCESS_BEGIN();

  if(linkaddr_node_addr.u8[0] == 1) {
    tsch_set_coordinator(1);
  }
  NETSTACK_MAC.on();

  etimer_set(&send_timer, CLOCK_SECOND / 4);
  etimer_set(&report_timer, 10 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&send_timer)
                             || etimer_expired(&report_timer));

    if(etimer_expired(&send_timer)) {
      etimer_reset(&send_timer);
      if(linkaddr_node_addr.u8[0] == 2 && tsch_is_associated) {
        packetbuf_clear();
        packetbuf_copyfrom(payload, sizeof(payload));
        packetbuf_set_addr(PACKETBUF_ADDR_RECEIVER, &linkaddr_null);
        packetbuf_set_addr(PACKETBUF_ADDR_SENDER, &linkaddr_node_addr);
        NETSTACK_MAC.send(sent, NULL);
      }
    }

    if(etimer_expired(&report_timer)) {
      etimer_reset(&report_timer);
      energest_flush();
      listen = energest_type_time(ENERGEST_TYPE_LISTEN);
      total = ENERGEST_GET_TOTAL_TIME();
      LOG_INFO("Report: associated %u listen %lu per mille, ok %u failed %u other %u, cca-busy %u\n",
               tsch_is_associated,
               (unsigned long)(1000 * (listen - last_listen) / (total - last_total)),
               sent_ok, sent_collision, sent_other, cca_busy);
      last_listen = listen;
      last_total = total;
      sent_ok = sent_collision = sent_other = cca_busy = 0;
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
