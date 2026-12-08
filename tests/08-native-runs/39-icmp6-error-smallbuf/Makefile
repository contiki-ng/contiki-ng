CONTIKI_PROJECT = test-icmp6-error-smallbuf
all: $(CONTIKI_PROJECT)

TARGET = native
MODULES += os/services/unit-test
CFLAGS += -g -O1 -fsanitize=address -fno-omit-frame-pointer
LDFLAGS += -fsanitize=address
LDFLAGS_WERROR =

include ../../../Makefile.include

# The native target defaults to GCC; use the compiler that ships the
# AddressSanitizer runtime used by this test.
CC = clang
LD = clang
