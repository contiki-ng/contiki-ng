CONTIKI_PROJECT = test-coap-leds
all: $(CONTIKI_PROJECT)

TARGET = native

CONTIKI = ../../..
include $(CONTIKI)/Makefile.dir-variables

MODULES += $(CONTIKI_NG_APP_LAYER_DIR)/coap
MODULES += os/services/unit-test
PROJECTDIRS += $(CONTIKI)/examples/coap/coap-example-server
MODULES_REL += $(CONTIKI)/examples/coap/coap-example-server/resources

include $(CONTIKI)/Makefile.include
