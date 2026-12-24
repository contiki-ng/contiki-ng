#include "contiki.h"
#include "sys/rtimer.h"
#include "sys/log.h"

#define LOG_MODULE "Busywait"
#define LOG_LEVEL LOG_LEVEL_INFO

/* Busy-wait lengths to check, in microseconds. 2200 us is the default TSCH
 * receive wait; 400 us is the CSMA ACK wait. */
static const uint16_t waits_us[] = { 400, 1800, 2200, 2600 };
#define NUM_WAITS (sizeof(waits_us) / sizeof(waits_us[0]))

/* How much later than its deadline a busy-wait may end */
#define TOLERANCE_US 10

static rtimer_clock_t elapsed[NUM_WAITS];
static struct rtimer rt;

PROCESS(node_process, "Busy-wait test");
AUTOSTART_PROCESSES(&node_process);

/* Runs in rtimer context, like the busy-waits in TSCH slot operation. */
static void
measure(struct rtimer *t, void *ptr)
{
  unsigned i;

  for(i = 0; i < NUM_WAITS; i++) {
    rtimer_clock_t t0 = RTIMER_NOW();
    RTIMER_BUSYWAIT(US_TO_RTIMERTICKS(waits_us[i]));
    elapsed[i] = RTIMER_NOW() - t0;
  }
  process_poll(&node_process);
}

PROCESS_THREAD(node_process, ev, data)
{
  static struct etimer et;
  unsigned i;
  int failed = 0;

  PROCESS_BEGIN();

  etimer_set(&et, CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));

  /* The first 400 us wait straddles the process wait's deadline. The
   * process cannot resume until the rtimer callback returns. */
  rtimer_set(&rt, RTIMER_NOW() + US_TO_RTIMERTICKS(1000), 0, measure, NULL);
  RTIMER_BUSYWAIT(US_TO_RTIMERTICKS(1200));
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);

  for(i = 0; i < NUM_WAITS; i++) {
    unsigned long want = US_TO_RTIMERTICKS(waits_us[i]);
    unsigned long got = elapsed[i];
    int ok = got >= want && got - want <= US_TO_RTIMERTICKS(TOLERANCE_US);

    LOG_INFO("Busy-wait of %u us took %lu ticks (want %lu): %s\n",
             waits_us[i], got, want, ok ? "ok" : "too long");
    if(!ok) {
      failed = 1;
    }
  }
  LOG_INFO("Busy-wait test %s\n", failed ? "FAILED" : "OK");

  PROCESS_END();
}
