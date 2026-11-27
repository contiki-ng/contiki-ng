/*
 * Test for a 6P request that fails inside the MAC send call.
 *
 * The node runs TSCH but never associates, since there is no coordinator.
 * TSCH then drops every outgoing frame and calls the sent callback before
 * send() returns. The node sends one 6P ADD request to a made-up peer.
 *
 * The request has failed, so the transaction should end and the SeqNum
 * for the peer should stay at 0. The SF should hear about the failure once.
 */
#include "contiki.h"
#include "net/mac/tsch/tsch.h"
#include "net/mac/tsch/sixtop/sixtop.h"
#include "net/mac/tsch/sixtop/sixp.h"
#include "net/mac/tsch/sixtop/sixp-nbr.h"
#include "net/mac/tsch/sixtop/sixp-pkt.h"
#include "net/mac/tsch/sixtop/sixp-trans.h"
#include "sys/log.h"

#define LOG_MODULE "Test"
#define LOG_LEVEL LOG_LEVEL_INFO

#define TEST_SFID 0xf0

static const linkaddr_t peer = { { 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02 } };
static unsigned failures;
static unsigned timeouts;

PROCESS(test_process, "6P sync failure test");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
static void
sf_input(sixp_pkt_type_t type, sixp_pkt_code_t code, const uint8_t *body,
         uint16_t body_len, const linkaddr_t *src_addr)
{
}
/*---------------------------------------------------------------------------*/
static void
sf_timeout(sixp_pkt_cmd_t cmd, const linkaddr_t *peer_addr)
{
  timeouts++;
  LOG_INFO("SF timeout callback\n");
}
/*---------------------------------------------------------------------------*/
static const sixtop_sf_t test_sf = {
  TEST_SFID, 10 * CLOCK_SECOND, NULL, sf_input, sf_timeout, NULL
};
/*---------------------------------------------------------------------------*/
static void
sent(void *arg, uint16_t arg_len, const linkaddr_t *dest_addr,
     sixp_output_status_t status)
{
  if(status == SIXP_OUTPUT_STATUS_FAILURE) {
    failures++;
  }
  LOG_INFO("Sent callback: %s\n",
           status == SIXP_OUTPUT_STATUS_SUCCESS ? "success" : "failure");
}
/*---------------------------------------------------------------------------*/
static void
report(const char *when)
{
  sixp_trans_t *trans = sixp_trans_find(&peer);
  sixp_nbr_t *nbr = sixp_nbr_find(&peer);

  LOG_INFO("Report %s: trans %s state %d seqno %d failures %u timeouts %u\n",
           when, trans != NULL ? "yes" : "no",
           trans != NULL ? (int)sixp_trans_get_state(trans) : -1,
           nbr != NULL ? (int)sixp_nbr_get_next_seqno(nbr) : -1,
           failures, timeouts);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  uint8_t body[4] = { 0, 0, SIXP_PKT_CELL_OPTION_TX, 1 };
  int ret;

  PROCESS_BEGIN();

  sixtop_add_sf(&test_sf);

  etimer_set(&et, 5 * CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));

  LOG_INFO("Associated: %u\n", tsch_is_associated);
  ret = sixp_output(SIXP_PKT_TYPE_REQUEST,
                    (sixp_pkt_code_t)(uint8_t)SIXP_PKT_CMD_ADD, TEST_SFID,
                    body, sizeof(body), &peer, sent, NULL, 0);
  LOG_INFO("sixp_output returned %d\n", ret);
  report("now");

  etimer_set(&et, 20 * CLOCK_SECOND);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
  report("after 20 s");
  LOG_INFO("Done\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
