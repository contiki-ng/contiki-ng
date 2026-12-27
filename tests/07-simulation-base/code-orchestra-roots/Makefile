CONTIKI_PROJECT = node
all: $(CONTIKI_PROJECT)

CONTIKI = ../../..

MAKE_MAC = MAKE_MAC_TSCH
MODULES += $(CONTIKI_NG_SERVICES_DIR)/orchestra

MAKE_ROUTING = MAKE_ROUTING_RPL_CLASSIC
CFLAGS += -DRPL_CONF_MOP=RPL_MOP_STORING_NO_MULTICAST

CFLAGS += -DORCHESTRA_CONF_RULES="{&eb_per_time_source,&unicast_per_neighbor_rpl_storing,&special_for_root,&default_common}"

include $(CONTIKI)/Makefile.include
