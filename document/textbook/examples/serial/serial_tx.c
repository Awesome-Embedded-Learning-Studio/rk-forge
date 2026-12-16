/* nanosleep 和 cfmakeraw 不在严格 C 标准里，打开对应的特性声明。 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "frame.h"

/* 发送端也把串口设成 raw、115200、8N1，和接收端一致。 */
static int setup_serial(int fd)
{
    struct termios tio;

    if (tcgetattr(fd, &tio) != 0) {
        perror("tcgetattr");
        return -1;
    }
    cfmakeraw(&tio);
    cfsetispeed(&tio, B115200);
    cfsetospeed(&tio, B115200);
    tio.c_cflag |= CREAD;
    if (tcsetattr(fd, TCSANOW, &tio) != 0) {
        perror("tcsetattr");
        return -1;
    }
    return 0;
}

static long parse_long(const char *s)
{
    return strtol(s, NULL, 10);
}

/* 把一笔 write 拆成每次 K 字节，写之间歇 delay_ms 毫秒。
 * len 用 FRAME_SIZE 发完整帧，用 3 发半帧。 */
static int send_bytes(int fd, const unsigned char *buf, size_t len,
                      size_t split, long delay_ms)
{
    size_t off;

    for (off = 0; off < len; off += split) {
        size_t chunk = len - off < split ? len - off : split;
        ssize_t n = write(fd, buf + off, chunk);
        if (n < 0) {
            perror("write");
            return -1;
        }
        if (delay_ms > 0) {
            struct timespec ts = {
                .tv_sec = delay_ms / 1000,
                .tv_nsec = (delay_ms % 1000) * 1000000L,
            };
            nanosleep(&ts, NULL);
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *tty_path = NULL;
    long count = 20, split = FRAME_SIZE, delay_ms = 10, corrupt = 0;
    int drop_half = 0;
    int i, fd;
    unsigned char frame[FRAME_SIZE];
    long seq;

    /* 解析参数：不认识的参数当 tty 路径。 */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--count") == 0 && i + 1 < argc)
            count = parse_long(argv[++i]);
        else if (strcmp(argv[i], "--split") == 0 && i + 1 < argc)
            split = parse_long(argv[++i]);
        else if (strcmp(argv[i], "--delay") == 0 && i + 1 < argc)
            delay_ms = parse_long(argv[++i]);
        else if (strcmp(argv[i], "--corrupt") == 0 && i + 1 < argc)
            corrupt = parse_long(argv[++i]);
        else if (strcmp(argv[i], "--drop-half") == 0)
            drop_half = 1;
        else
            tty_path = argv[i];
    }
    if (tty_path == NULL || count < 1 || split < 1) {
        fprintf(stderr,
                "用法：%s <tty路径> [--count N] [--split K] [--delay 毫秒] "
                "[--corrupt K] [--drop-half]\n", argv[0]);
        return 1;
    }

    fd = open(tty_path, O_WRONLY | O_NOCTTY);
    if (fd < 0) {
        perror(tty_path);
        return 1;
    }
    if (setup_serial(fd) != 0) {
        close(fd);
        return 1;
    }

    for (seq = 1; seq <= count; seq++) {
        frame_build((unsigned char)seq, (unsigned)seq * 10, frame);
        if (corrupt == seq)
            frame[5] ^= 0x01; /* 把校验字节改坏一位 */
        size_t len = (drop_half && seq == count) ? 3 : FRAME_SIZE;
        if (send_bytes(fd, frame, len, (size_t)split, delay_ms) != 0) {
            close(fd);
            return 1;
        }
    }

    close(fd);
    return 0;
}
