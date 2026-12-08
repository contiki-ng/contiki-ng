/**
 * \file
 *         Test that ICMPv6 errors do not write past a small packet buffer.
 */
#include "contiki.h"
#include "unit-test.h"
#include "net/ipv6/uip.h"
#include "net/ipv6/uip-icmp6.h"

#include <stdio.h>
#include <string.h>

PROCESS(test_process, "ICMPv6 error small buffer tests");
AUTOSTART_PROCESSES(&test_process);
/*---------------------------------------------------------------------------*/
/* A 127-byte IPv6/UDP packet, smaller than UIP_LINK_MTU but larger
 * than the configured 140-byte buffer less the ICMPv6 error headers. */
static void
build_packet(void)
{
  memset(uip_buf, 0, sizeof(uip_buf));

  uip_buf[0] = 0x60;            /* Version, traffic class, flow label */
  uip_buf[4] = 0x00;            /* Payload length 87 */
  uip_buf[5] = 0x57;
  uip_buf[6] = UIP_PROTO_UDP;
  uip_buf[7] = 1;               /* Hop limit 1 */
  uip_buf[8] = 0xfd;            /* Source fd00::1 */
  uip_buf[9] = 0x00;
  uip_buf[23] = 0x01;
  uip_buf[24] = 0xfd;           /* Destination fd00::2 */
  uip_buf[25] = 0x00;
  uip_buf[39] = 0x02;

  uip_len = 127;
  uip_ext_len = 0;
  uip_last_proto = UIP_PROTO_UDP;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(error_fits_buffer, "an ICMPv6 error stays within uip_buf");
UNIT_TEST(error_fits_buffer)
{
  UNIT_TEST_BEGIN();
  UNIT_TEST_ASSERT(UIP_BUFSIZE == 140);
  build_packet();
  uip_icmp6_error_output(ICMP6_DST_UNREACH, 0, 0);
  UNIT_TEST_ASSERT(uip_len <= sizeof(uip_buf));
  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  PROCESS_BEGIN();
  printf("Run unit-test\n");
  UNIT_TEST_RUN(error_fits_buffer);
  if(!UNIT_TEST_PASSED(error_fits_buffer)) {
    printf("=check-me= FAILED\n");
  }
  printf("=check-me= DONE\n");
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
