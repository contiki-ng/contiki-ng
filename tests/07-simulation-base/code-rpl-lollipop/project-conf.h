#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* Number of global repairs the root runs, one every 10 s, before it
 * restarts. 20 takes the DAG version from 240 (RPL_LOLLIPOP_INIT) through
 * 255 into the circular region, to 4. */
#define TEST_REPAIRS 20
/* When the root restarts, in seconds */
#define TEST_RESTART_AT 300

#endif /* PROJECT_CONF_H_ */
