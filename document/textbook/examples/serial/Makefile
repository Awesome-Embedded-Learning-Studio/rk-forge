CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra

all: serial_rx serial_tx

serial_rx: serial_rx.c frame.c frame.h
	$(CC) $(CFLAGS) -o $@ serial_rx.c frame.c

serial_tx: serial_tx.c frame.c frame.h
	$(CC) $(CFLAGS) -o $@ serial_tx.c frame.c

test: all
	./test.sh

clean:
	rm -f serial_rx serial_tx

.PHONY: all test clean
