#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/*
 * The test calls the LwM2M CoAP handler directly. It registers with no
 * server, so the registration client is left out.
 */
#define LWM2M_ENGINE_CONF_USE_RD_CLIENT 0

/* Room for the configured server and two instances created by requests. */
#define LWM2M_SERVER_CONF_MAX_COUNT 3

#endif /* PROJECT_CONF_H_ */
