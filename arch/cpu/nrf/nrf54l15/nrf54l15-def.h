/*
 * Copyright (c) 2026, RISE Research Institutes of Sweden AB
 * All rights reserved.
 *
 * Author: Joakim Eriksson <joakim.eriksson@ri.se>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * CPU capabilities description for the nRF54L15 application core.
 * Keep the structure aligned with existing nRF ports.
 */
#ifndef NRF54L15_DEF_H_
#define NRF54L15_DEF_H_

#define NRF_HAS_UARTE   1
#define NRF_HAS_USB     0

/* WDT30 is a secure-only peripheral; WDT31 also has a non-secure
   mapping. */
#ifndef NRF_WATCHDOG_CONF_INSTANCE
#define NRF_WATCHDOG_CONF_INSTANCE 30
#endif

/* nrf_802154 acknowledges received frames in hardware within the
 * turnaround time; a software ACK from CSMA would only follow late. */
#ifndef CSMA_CONF_SEND_SOFT_ACK
#define CSMA_CONF_SEND_SOFT_ACK 0
#endif

/* SystemInit selects the 128 MHz PLL unless the application asks for
   another frequency, see os/sys/cycles.h. */
#ifdef NRF_CONFIG_CPU_FREQ_MHZ
#define CYCLES_CONF_HZ (NRF_CONFIG_CPU_FREQ_MHZ * 1000000)
#else
#define CYCLES_CONF_HZ 128000000
#endif

#endif /* NRF54L15_DEF_H_ */
