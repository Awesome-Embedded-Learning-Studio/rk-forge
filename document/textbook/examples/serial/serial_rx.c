#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "frame.h"

/* 把打开的串口设成 raw 模式、115200 波特、8N1、关回显。
 * 两个 flag 名的解释见正文。 */
static int setup_serial(int fd)
{
    struct termios tio;

    if (tcgetattr(fd, &tio) != 0) {
        perror("tcgetattr");
        return -1;
    }
    cfmakeraw(&tio);                       /* 关掉一切加工：不做行编辑、不翻译换行 */
    cfsetispeed(&tio, B115200);            /* 输入波特率 */
    cfsetospeed(&tio, B115200);            /* 输出波特率 */
    tio.c_cflag |= CREAD;                  /* 允许接收 */
    tio.c_cc[VMIN] = 0;                    /* read 不等待：有多少拿多少 */
    tio.c_cc[VTIME] = 0;                   /* read 也不定时限，配合 poll 用 */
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

static int parse_args(int argc, char **argv, const char **tty_path,
                      long *timeout_ms, int *busy)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            *timeout_ms = parse_long(argv[++i]);
        } else if (strcmp(argv[i], "--busy") == 0) {
            *busy = 1;
        } else {
            *tty_path = argv[i];
        }
    }
    if (*tty_path == NULL || *timeout_ms < 0) {
        fprintf(stderr,
                "用法：%s <tty路径> [--timeout 毫秒] [--busy]\n", argv[0]);
        return -1;
    }
    return 0;
}

/* 距离最近一次收到数据过去了多少毫秒。 */
static long ms_since(const struct timespec *last)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec - last->tv_sec) * 1000L
         + (now.tv_nsec - last->tv_nsec) / 1000000L;
}

int main(int argc, char **argv)
{
    const char *tty_path = NULL;
    long timeout_ms = 500;
    int busy = 0;
    int fd;
    struct frame_parser parser;
    unsigned long ok = 0, err = 0;
    int partial = 0;

    if (parse_args(argc, argv, &tty_path, &timeout_ms, &busy) != 0)
        return 1;

    fd = open(tty_path, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror(tty_path);
        return 1;
    }
    if (setup_serial(fd) != 0) {
        close(fd);
        return 1;
    }
    if (busy && fcntl(fd, F_SETFL, O_NONBLOCK) != 0) {
        /* 空转模式要的是 read 立刻返回，没有数据就返回 -1。 */
        perror("fcntl");
        close(fd);
        return 1;
    }

    frame_parser_init(&parser);

    struct timespec last;
    clock_gettime(CLOCK_MONOTONIC, &last);

    for (;;) {
        unsigned char buf[64];
        ssize_t n;
        int i;

        if (busy) {
            /* 不用 poll：read 不带阻塞，没有数据就自己空转再试。
             * 真实串口上无数据返回 -1 和 EAGAIN；pty 上可能返回 0，
             * 两种都按"这一下没数据"处理。 */
            n = read(fd, buf, sizeof buf);
            if (n <= 0) {
                if (ms_since(&last) > timeout_ms)
                    break; /* 超过时限没有数据，退出 */
                continue;
            }
        } else {
            /* poll 等数据，timeout 毫秒没有数据就返回 0，退出循环。 */
            struct pollfd pfd = { .fd = fd, .events = POLLIN };
            int ready = poll(&pfd, 1, (int)timeout_ms);
            if (ready <= 0)
                break;
            n = read(fd, buf, sizeof buf);
        }
        if (n <= 0)
            break;

        clock_gettime(CLOCK_MONOTONIC, &last);
        for (i = 0; i < n; i++) {
            unsigned char seq;
            unsigned value;
            int r = frame_feed(&parser, buf[i], &seq, &value);
            if (r == 1) {
                ok++;
                printf("frame seq=%u value=%u\n", seq, value);
                fflush(stdout);
            } else if (r == -1) {
                err++;
            }
        }
    }

    /* 结束时状态机没回到找帧头，说明手里还攥着半帧。 */
    if (parser.state != 0)
        partial = 1;
    printf("total=%lu ok=%lu err=%d partial=%d\n",
           ok + err, ok, (int)err, partial);
    close(fd);
    return 0;
}
