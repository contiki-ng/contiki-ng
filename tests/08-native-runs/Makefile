RUN_FILE = 1

EXAMPLESDIR = ../../


EXAMPLES = \
tests/07-simulation-base/code-data-structures/native:./01-test-data-structures.sh \
examples/mqtt-client/native:./02-mqtt-client-31.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_3_1 \
examples/mqtt-client/native:./03-mqtt-client-31-valgrind.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_3_1 \
examples/mqtt-client/native:./04-mqtt-client-311.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_3_1_1 \
examples/mqtt-client/native:./05-mqtt-client-311-valgrind.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_3_1_1 \
examples/mqtt-client/native:./06-mqtt-client-5.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_5 \
examples/mqtt-client/native:./07-mqtt-client-5-valgrind.sh:DEFINES=MQTT_CLIENT_CONF_ORG_ID=\\\"travis-test\\\",MQTT_CLIENT_CONF_LOG_LEVEL=LOG_LEVEL_DBG,MQTT_CONF_VERSION=MQTT_PROTOCOL_VERSION_5 \
examples/hello-world/native:./08-native-ping.sh \
examples/coap/coap-example-server/native:./09-native-coap.sh \
examples/snmp-server/native:./10-snmp-server.sh \
tests/08-native-runs/11-aes-ccm/native:./11-aes-ccm.sh \
tests/08-native-runs/12-heapmem/native:./12-heapmem.sh:DEFINES=HEAPMEM_DEBUG=0 \
tests/08-native-runs/12-heapmem/native:./12-heapmem.sh:DEFINES=HEAPMEM_DEBUG=1 \
tests/08-native-runs/13-coffee/native:./13-coffee.sh \
tests/08-native-runs/14-sha-256/native:./14-sha-256.sh \
tests/08-native-runs/15-ieee802154-security/native:./15-ieee802154-security.sh \
tests/08-native-runs/16-cbor/native:./16-cbor.sh \
tests/08-native-runs/17-process-mutex/native:./17-process-mutex.sh \
tests/08-native-runs/18-ecc/native:./18-ecc.sh \
tests/08-native-runs/19-bitrev/native:./19-bitrev-test.sh \
tests/08-native-runs/20-random/native:./20-random.sh \
tests/08-native-runs/21-coffee-validation/native:./21-coffee-validation.sh \
tests/08-native-runs/23-uiplib/native:./23-uiplib.sh \
tests/08-native-runs/21-dbg-io/native:./21-dbg-io.sh \
tests/08-native-runs/24-antelope/native:./24-antelope.sh \
tests/08-native-runs/25-mqtt-prop/native:./25-mqtt-prop.sh \
tests/08-native-runs/26-ip64/native:./26-ip64.sh \
tests/08-native-runs/27-ip64-tap/native:./27-ip64-tap.sh \
tests/08-native-runs/27-ip64-tap/native:./27-ip64-tap.sh:DEFINES=IP64_CONF_DHCP=1 \
tests/08-native-runs/28-coap-parse/native:./28-coap-parse.sh \
tests/08-native-runs/29-jsonparse/native:./29-jsonparse.sh \
tests/08-native-runs/30-cycles/native:./30-cycles.sh \
tests/08-native-runs/31-coap-link-format/native:./31-coap-link-format.sh \
tests/08-native-runs/32-lwm2m-tlv/native:./32-lwm2m-tlv.sh \
tests/08-native-runs/33-etimer/native:./33-etimer.sh \
tests/08-native-runs/34-tcp-rst/native:./34-tcp-rst.sh \
tests/08-native-runs/35-nat64-tcp-rst/native:./35-nat64-tcp-rst.sh \
tests/08-native-runs/36-rpl-srh/native:./36-rpl-srh.sh \
tests/08-native-runs/36-rpl-srh/native:./36-rpl-srh.sh:MAKE_ROUTING=MAKE_ROUTING_RPL_CLASSIC \
tests/08-native-runs/36-rpl-srh/native:./36-rpl-srh.sh:DEFINES=UIP_CONF_BUFFER_SIZE=160 \
tests/08-native-runs/36-rpl-srh/native:./36-rpl-srh.sh:MAKE_ROUTING=MAKE_ROUTING_RPL_CLASSIC:DEFINES=UIP_CONF_BUFFER_SIZE=160 \

include ../Makefile.compile-test
