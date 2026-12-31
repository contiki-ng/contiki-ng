/*
 * Copyright (c) 2024, RISE Research Institutes of Sweden AB
 * Copyright (c) 2020, Industrial Systems Institute (ISI), Patras, Greece
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 */

/**
 * \file
 *      EDHOC plugtest resource [RFC9528] with CoAP Block-Wise Transfer [RFC7959]
 * \author
 *      Lidia Pocero <pocero@isi.gr>, Peter A Jonsson, Rikard Höglund
 */

#include <stdio.h>
#include <string.h>
#include "coap-engine.h"
#include "coap.h"
#include "edhoc-server.h"

#include "sys/log.h"
#define LOG_MODULE "res-edhoc"
#define LOG_LEVEL LOG_LEVEL_EDHOC

/*---------------------------------------------------------------------------*/
edhoc_server_t servidor;

static uint8_t msg_rx[EDHOC_MAX_PAYLOAD_LEN];
static size_t msg_rx_len;

static void res_edhoc_post_handler(coap_message_t *request,
                                   coap_message_t *response,
                                   uint8_t *buffer,
                                   uint16_t preferred_size,
                                   int32_t *offset);

RESOURCE(res_edhoc, "title=\"EDHOC resource\"", NULL,
         res_edhoc_post_handler, NULL, NULL);

/*---------------------------------------------------------------------------*/
/*
 * Reject a request through the CoAP engine's error path. An error code set
 * only on the response would be replaced by the engine's Block2 handling
 * when the request carries a Block2 option, because the response has no
 * payload.
 */
static void
reject_request(coap_status_t code, const char *reason)
{
  coap_status_code = code;
#if COAP_MESSAGE_ON_ERROR
  coap_error_message = reason;
#else
  (void)reason;
#endif
}

/*---------------------------------------------------------------------------*/
/* Example allows only one request on time. There are no checks for multiple access !!! */
static void
res_edhoc_post_handler(coap_message_t *request,
                       coap_message_t *response,
                       uint8_t *buffer,
                       uint16_t preferred_size,
                       int32_t *offset)
{
  if(edhoc_ctx == NULL) {
    reject_request(SERVICE_UNAVAILABLE_5_03, "NoEdhocContext");
    return;
  }

  if(*offset == 0) {
    if(coap_block1_handler(request, response, msg_rx, &msg_rx_len,
                           EDHOC_MAX_PAYLOAD_LEN)) {
      LOG_DBG("handler (%d)\n", (int)msg_rx_len);
      LOG_DBG_BYTES(msg_rx, msg_rx_len);
      LOG_DBG_("\n");
      return;
    } else {
      LOG_DBG("RX msg (%d)\n", (int)msg_rx_len);
      LOG_DBG_BYTES(msg_rx, msg_rx_len);
      LOG_DBG_("\n");
      /*
       * The reply, if any, is set as the response payload here. A rejected
       * request gets an empty payload, which must not be replaced by the
       * stored reply of another peer.
       */
      edhoc_server_process(request, response, &servidor, msg_rx, msg_rx_len);
    }
    coap_set_header_block1(response, request->block1_num, 0,
                           request->block1_size);

    /*
     * If the reply does not fit in one block, a non-zero offset makes the
     * CoAP engine send its first block with a Block2 option.
     */
    if(response->payload_len > preferred_size) {
      *offset = preferred_size;
    }
  } else {
    /*
     * A request for a later block of the reply. Only the peer of the
     * ongoing handshake may read the stored reply.
     */
    if(edhoc_ctx->buffers.tx_sz == 0 ||
       !uip_ipaddr_cmp(&request->src_ep->ipaddr, &servidor.con_ipaddr)) {
      LOG_WARN("Block2 request without a reply for this peer\n");
      reject_request(BAD_REQUEST_4_00, "NoReplyForPeer");
      return;
    }

    /*
     * A client whose request was sent in blocks keeps the last Block1
     * option in its requests for later reply blocks. The option is echoed,
     * or the CoAP engine rejects the request as Block1 unaware.
     */
    if(coap_is_option(request, COAP_OPTION_BLOCK1)) {
      coap_set_header_block1(response, request->block1_num, 0,
                             request->block1_size);
    }

    /*
     * The offset is left unchanged, so the CoAP engine takes the block
     * from the stored reply and rejects an offset beyond its end.
     */
    coap_set_status_code(response, CHANGED_2_04);
    response->payload = (uint8_t *)edhoc_ctx->buffers.msg_tx;
    response->payload_len = edhoc_ctx->buffers.tx_sz;
  }
}
/*---------------------------------------------------------------------------*/