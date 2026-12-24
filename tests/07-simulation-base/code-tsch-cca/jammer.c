/*
 * Jammer for the TSCH CCA test. From TEST_JAM_START on, it sends 100-byte
 * frames back to back for 50 ms, then stays quiet for 50 ms, on channel 20.
 */
#include "contiki.h"
#include "net/netstack.h"
#include "dev/radio.h"

#define TEST_JAM_START (60 * CLOCK_SECOND)

PROCESS(jammer_process, "Jammer");
AUTOSTART_PROCESSES(&jammer_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(jammer_process, ev, data)
{
  static struct etimer et;
  static uint8_t frame[100];
  static clock_time_t burst_end;

  PROCESS_BEGIN();

  NETSTACK_MAC.off();
  NETSTACK_RADIO.set_value(RADIO_PARAM_CHANNEL, 20);
  NETSTACK_RADIO.set_value(RADIO_PARAM_TX_MODE, 0);

  etimer_set(&et, TEST_JAM_START);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  NETSTACK_RADIO.on();

  while(1) {
    burst_end = clock_time() + CLOCK_SECOND / 20;
    while(clock_time() < burst_end) {
      if(NETSTACK_RADIO.send(frame, sizeof(frame)) != RADIO_TX_OK) {
        break;
      }
    }
    etimer_set(&et, CLOCK_SECOND / 20);
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
