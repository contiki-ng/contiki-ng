/* node.c starts the MAC explicitly via NETSTACK_MAC.on(). */
#define TSCH_CONF_AUTOSTART 0

/* Keep RPL parent changes and TSCH association visible, so that a failing
 * run in CI carries enough context to diagnose it. Per-slot TSCH logging
 * stays off: it is very verbose and is lossy under load. */
#define LOG_CONF_LEVEL_RPL              LOG_LEVEL_WARN
#define LOG_CONF_LEVEL_MAC              LOG_LEVEL_INFO

/* Optionally use OF0, so that a better-ranked parent is always preferred and
 * a scripted move switches the RPL parent (and the TSCH time source) quickly. */
#ifdef TEST_CONF_USE_OF0
#define RPL_CONF_OF_OCP                 RPL_OCP_OF0
#define RPL_CONF_SUPPORTED_OFS          { &rpl_of0 }
#endif
