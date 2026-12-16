# uptool 的构建文件。
#
#   make                  编出 ./uptool
#   make test             编译后运行固定输入测试
#   make clean            删掉编译产物

CC      ?= cc
CFLAGS  ?= -Wall -Wextra -std=c11 -O2
OBJS    := uptool.o uptime_read.o duration.o

all: uptool

uptool: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c uptime_read.h duration.h
	$(CC) $(CFLAGS) -c -o $@ $<

test: all
	./test.sh

clean:
	rm -f uptool *.o

.PHONY: all test clean
