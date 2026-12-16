CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra

# 帧解析器复用第五篇单元 B 的 serial，不拷贝，用相对路径编进来。
SERIAL = ../serial

all: collector monitor

collector: collector.c $(SERIAL)/frame.c $(SERIAL)/frame.h
	$(CC) $(CFLAGS) -I$(SERIAL) -o $@ collector.c $(SERIAL)/frame.c -lpthread

monitor: monitor.c
	$(CC) $(CFLAGS) -o $@ monitor.c

test: all
	./test.sh

clean:
	rm -f collector monitor

.PHONY: all test clean
