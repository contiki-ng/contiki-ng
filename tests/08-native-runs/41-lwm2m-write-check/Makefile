CONTIKI_PROJECT = test-lwm2m-write-check
all: $(CONTIKI_PROJECT)

TARGET = native

MODULES += os/services/unit-test
MODULES += os/net/app-layer/coap
MODULES += os/services/lwm2m

CONTIKI = ../../..
include $(CONTIKI)/Makefile.include
