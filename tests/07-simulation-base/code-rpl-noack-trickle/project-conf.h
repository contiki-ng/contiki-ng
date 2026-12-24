#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* Run RPL lite without DAO-ACK, which is a supported option */
#define RPL_CONF_WITH_DAO_ACK 0

/* The test reads RPL's DIO timer and DAO logs */
#define LOG_CONF_LEVEL_RPL LOG_LEVEL_INFO

#endif /* PROJECT_CONF_H_ */
