/* collector：从串口收帧，加时间戳写日志文件，同时经 TCP 转发给监控端。
 *
 * 两个线程：
 *   rx 线程  从 tty 读字节、解帧，把记录推进有界队列；
 *   主线程   从队列取记录，写日志文件并发给监控端。
 * 网络断了进入缓存模式，每秒重连一次，恢复后按序号补发。
 * SIGINT/SIGTERM 停线程、关文件和串口，打印统计后以 0 退出。
 * SIGXFSZ（日志写不进，例如磁盘写满）当作文件不可写：停写文件，
 * 保留缓存，继续发网络，计入 file_errors。 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "frame.h"

struct record {
    unsigned long seq; /* 记录序号，collector 自己从 1 递增，与帧里的 seq 无关 */
    unsigned value;    /* 帧里的 value 字段 */
    char ts[32];       /* 收到这条记录的时间 */
};

/* ---------- 停止标志与统计（信号处理里只置标志，不做别的事） ---------- */
static atomic_int g_stop, g_report;
static volatile sig_atomic_t g_file_dead = 0;

static atomic_ulong st_received, st_dropped, st_errors;
static unsigned long st_logged, st_sent, st_resent, st_file_errors;

static void on_report(int sig) { (void)sig; g_report = 1; }

static void on_stop_signal(int sig) { (void)sig; g_stop = 1; }
static void on_xfsz(int sig) { (void)sig; g_file_dead = 1; }

/* ---------- 有界队列：rx 线程入队，主线程出队 ---------- */
static struct record *g_queue;
static size_t g_q_cap, g_q_head, g_q_count;
static pthread_mutex_t g_q_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_q_cond = PTHREAD_COND_INITIALIZER;

static void queue_push(const struct record *r)
{
    pthread_mutex_lock(&g_q_lock);
    if (g_q_count == g_q_cap) {
        /* 队列满了：丢掉最旧的一条腾位置，并计数。 */
        g_q_head = (g_q_head + 1) % g_q_cap;
        g_q_count--;
        st_dropped++;
    }
    g_queue[(g_q_head + g_q_count) % g_q_cap] = *r;
    g_q_count++;
    pthread_cond_signal(&g_q_cond);
    pthread_mutex_unlock(&g_q_lock);
}

/* 取一条记录。超过 timeout_ms 毫秒还没有就返回 0，
 * 让主线程有机会看看停止标志和重连定时。 */
static int queue_pop(struct record *out, long timeout_ms)
{
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += timeout_ms / 1000;
    deadline.tv_nsec += (timeout_ms % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }

    pthread_mutex_lock(&g_q_lock);
    while (g_q_count == 0 && !g_stop) {
        if (pthread_cond_timedwait(&g_q_cond, &g_q_lock, &deadline) == ETIMEDOUT)
            break;
    }
    int got = 0;
    if (g_q_count > 0) {
        *out = g_queue[g_q_head];
        g_q_head = (g_q_head + 1) % g_q_cap;
        g_q_count--;
        got = 1;
    }
    pthread_mutex_unlock(&g_q_lock);
    return got;
}

/* ---------- 补发缓存：只有主线程碰它，不用加锁 ---------- */
static struct record *g_pending;
static size_t g_p_cap, g_p_head, g_p_count;

static void pending_push(const struct record *r)
{
    if (g_p_count == g_p_cap) {
        /* 缓存也满了：同样丢最旧，队列和缓存共用一个 dropped 计数。 */
        g_p_head = (g_p_head + 1) % g_p_cap;
        g_p_count--;
        st_dropped++;
    }
    g_pending[(g_p_head + g_p_count) % g_p_cap] = *r;
    g_p_count++;
}

/* ---------- 小工具 ---------- */
static void format_ts(char *buf, size_t len)
{
    struct timespec now;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &now);
    localtime_r(&now.tv_sec, &tm);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", &tm);
}

static long now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000L + now.tv_nsec / 1000000L;
}

static long parse_long(const char *s) { return strtol(s, NULL, 10); }

/* 和 serial_rx.c 里同一套：raw、115200 波特、8N1、关回显。 */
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
    tio.c_cc[VMIN] = 0;
    tio.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &tio) != 0) {
        perror("tcsetattr");
        return -1;
    }
    return 0;
}

/* ---------- rx 线程：读串口、解帧、入队 ---------- */
static int g_tty_fd = -1;

static void *rx_thread(void *arg)
{
    struct frame_parser parser;
    unsigned long next_seq = 0;

    (void)arg;
    frame_parser_init(&parser);

    while (!g_stop) {
        struct pollfd pfd = { .fd = g_tty_fd, .events = POLLIN };
        int ready = poll(&pfd, 1, 500);
        if (ready <= 0)
            continue; /* 500 ms 没数据，回头看看要不要停 */

        unsigned char buf[64];
        ssize_t n = read(g_tty_fd, buf, sizeof buf);
        if (n <= 0) {
            /* pty 上无数据时 read 可能返回 0 而不是报 EAGAIN，
             * 和第五篇单元 B 的 serial_rx 一样按没数据处理。 */
            continue;
        }
        for (ssize_t i = 0; i < n; i++) {
            unsigned char fseq;
            unsigned value;
            int r = frame_feed(&parser, buf[i], &fseq, &value);
            if (r == 1) {
                struct record rec;
                st_received++;
                rec.seq = ++next_seq;
                rec.value = value;
                format_ts(rec.ts, sizeof rec.ts);
                queue_push(&rec);
            } else if (r == -1) {
                st_errors++;
            }
        }
    }
    return NULL;
}

/* ---------- 网络：连接、发送、按序补发 ---------- */
static int net_connect(const char *host, int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        fprintf(stderr, "坏的地址：%s\n", host);
        close(fd);
        return -1;
    }
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) != 0) {
        close(fd); /* 连不上不打错误，缓存模式每秒重试一次 */
        return -1;
    }
    return fd;
}

/* 看一眼对端还在不在。对端正常退出时内核会送来关闭通知，这条连接
 * 会变成可读，而且读到 0 字节。网线被拔那种断法没有通知，这里查不出来。 */
static int peer_gone(int fd)
{
    struct pollfd p;
    char b;

    p.fd = fd;
    p.events = POLLIN;
    p.revents = 0;
    if (poll(&p, 1, 0) <= 0)
        return 0;
    if (p.revents & (POLLERR | POLLHUP))
        return 1;
    if ((p.revents & POLLIN) && recv(fd, &b, 1, MSG_PEEK | MSG_DONTWAIT) == 0)
        return 1;
    return 0;
}

/* 把一条记录变成一行发出去。resent 非 0 时在行尾加标记。
 * 返回 0 成功，-1 失败（对端关闭或链路出错）。 */
static int send_record(int fd, const struct record *r, int resent)
{
    char line[128];
    int len = snprintf(line, sizeof line,
                       "seq=%lu ts=%s value=%u%s\n", r->seq, r->ts, r->value,
                       resent ? " resent=1" : "");
    if (send(fd, line, (size_t)len, MSG_NOSIGNAL) != len)
        return -1;
    return 0;
}

/* 连上后把缓存里的记录按序号顺序补发。发到哪条断了，
 * 就从那条起留在缓存里等下一次重连。 */
static void flush_pending(int fd)
{
    while (g_p_count > 0) {
        struct record r = g_pending[g_p_head];
        if (peer_gone(fd) || send_record(fd, &r, 1) != 0)
            return;
        g_p_head = (g_p_head + 1) % g_p_cap;
        g_p_count--;
        st_resent++;
    }
}

static int parse_args(int argc, char **argv, const char **tty_path,
                      const char **log_path, const char **host, long *port,
                      long *qsize)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--log") == 0 && i + 1 < argc)
            *log_path = argv[++i];
        else if (strcmp(argv[i], "--host") == 0 && i + 1 < argc)
            *host = argv[++i];
        else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc)
            *port = parse_long(argv[++i]);
        else if (strcmp(argv[i], "--queue") == 0 && i + 1 < argc)
            *qsize = parse_long(argv[++i]);
        else
            *tty_path = argv[i];
    }
    if (*tty_path == NULL || *port < 1 || *port > 65535 || *qsize < 1) {
        fprintf(stderr,
                "用法：%s <tty路径> [--log 文件] [--host 地址] "
                "[--port 端口] [--queue 条数]\n", argv[0]);
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *tty_path = NULL;
    const char *log_path = "./statusd.log";
    const char *host = "127.0.0.1";
    long port = 18555, qsize = 64;
    int log_fd = -1;
    pthread_t rx_tid;
    struct sigaction sa;

    if (parse_args(argc, argv, &tty_path, &log_path, &host, &port, &qsize) != 0)
        return 1;

    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = on_stop_signal;
    if (sigaction(SIGINT, &sa, NULL) != 0 || sigaction(SIGTERM, &sa, NULL) != 0) {
        perror("sigaction");
        return 1;
    }
    sa.sa_handler = on_report;
    if (sigaction(SIGUSR1, &sa, NULL) != 0) {
        perror("sigaction");
        return 1;
    }
    sa.sa_handler = on_xfsz;
    if (sigaction(SIGXFSZ, &sa, NULL) != 0) {
        perror("sigaction");
        return 1;
    }

    g_tty_fd = open(tty_path, O_RDWR | O_NOCTTY);
    if (g_tty_fd < 0) {
        perror(tty_path);
        return 1;
    }
    if (setup_serial(g_tty_fd) != 0) {
        close(g_tty_fd);
        return 1;
    }

    log_fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log_fd < 0) {
        perror(log_path);
        close(g_tty_fd);
        return 1;
    }

    g_q_cap = (size_t)qsize;
    g_p_cap = (size_t)qsize;
    g_queue = calloc(g_q_cap, sizeof *g_queue);
    g_pending = calloc(g_p_cap, sizeof *g_pending);
    if (g_queue == NULL || g_pending == NULL) {
        fprintf(stderr, "内存不够\n");
        return 1;
    }

    if (pthread_create(&rx_tid, NULL, rx_thread, NULL) != 0) {
        fprintf(stderr, "起不了接收线程\n");
        return 1;
    }

    int connected = 0, net_fd = -1;
    long last_try = 0;

    while (!g_stop) {
        if (atomic_exchange(&g_report, 0)) {
            printf("live received=%lu logged=%lu pending=%zu dropped=%lu\n",
                   st_received, st_logged, g_p_count, st_dropped);
            fflush(stdout);
        }
        /* 没连上监控端时，每秒试一次；连上了就把缓存补发完。 */
        if (!connected && now_ms() - last_try >= 1000) {
            last_try = now_ms();
            net_fd = net_connect(host, (int)port);
            if (net_fd >= 0) {
                connected = 1;
                fprintf(stderr, "已连接 %s:%ld\n", host, port);
                flush_pending(net_fd);
                if (g_p_count > 0) {
                    /* 补发途中又断了，余下的留在缓存里 */
                    close(net_fd);
                    connected = 0;
                }
            }
        }

        struct record r;
        if (!queue_pop(&r, 200))
            continue;

        /* 写日志文件。g_file_dead 置 1 后不再写，错误计入 file_errors。 */
        if (!g_file_dead) {
            char line[128];
            int len = snprintf(line, sizeof line,
                               "seq=%lu ts=%s value=%u\n", r.seq, r.ts, r.value);
            if (write(log_fd, line, (size_t)len) != len) {
                st_file_errors++;
                g_file_dead = 1;
            } else {
                st_logged++;
            }
        }

        /* 发监控端。发之前看一眼对端还在不在，省得把这一条发进
         * 一条已经死掉的连接里。没连上或发送失败，记录进缓存等补发。 */
        if (connected && peer_gone(net_fd)) {
            close(net_fd);
            connected = 0;
            fprintf(stderr, "监控端断开，进入缓存模式\n");
        }
        if (!connected) {
            pending_push(&r);
        } else if (send_record(net_fd, &r, 0) == 0) {
            st_sent++;
        } else {
            close(net_fd);
            connected = 0;
            fprintf(stderr, "发送失败，进入缓存模式\n");
            pending_push(&r);
        }
    }

    pthread_join(rx_tid, NULL);
    close(log_fd);
    if (net_fd >= 0)
        close(net_fd);
    close(g_tty_fd);

    printf("stats received=%lu logged=%lu sent=%lu resent=%lu "
           "dropped=%lu errors=%lu file_errors=%lu\n",
           st_received, st_logged, st_sent, st_resent, st_dropped,
           st_errors, st_file_errors);
    free(g_queue);
    free(g_pending);
    return 0;
}
