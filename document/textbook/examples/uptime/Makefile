# uptime 的构建文件。
#
#   make                  用本机编译器编出 ./uptime
#   make test             编译后运行固定输入测试（只在本机编译时有意义）
#   make CC=aarch64-linux-gnu-gcc CROSS=aarch64
#                         交叉编译 ARM64 版本，产物 ./uptime-aarch64
#   make clean            删掉编译产物

CC      ?= cc
CFLAGS  ?= -Wall -Wextra -std=c11 -O2
CROSS   ?=
TARGET  := uptime$(if $(CROSS),-$(CROSS))

all: $(TARGET)

$(TARGET): uptime.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	rm -f uptime uptime-*

.PHONY: all test clean
