CONTIKI_PROJECT = node
all: $(CONTIKI_PROJECT)

MODULES += os/net/mac/tsch/sixtop
MAKE_MAC = MAKE_MAC_TSCH
MAKE_ROUTING = MAKE_ROUTING_NULLROUTING

CONTIKI = ../../..
include $(CONTIKI)/Makefile.include
