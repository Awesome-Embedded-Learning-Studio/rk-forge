/* monitor：监听 TCP 端口，把收到的每条状态记录打印成一行。
 * 对端断开后继续监听下一个连接，Ctrl-C 退出。 */
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;

static void on_stop_signal(int sig) { (void)sig; g_stop = 1; }

int main(int argc, char **argv)
{
    long port;
    int fd;
    struct sigaction sa;
    struct sockaddr_in addr;

    if (argc != 2) {
        fprintf(stderr, "用法：%s <端口>\n", argv[0]);
        return 1;
    }
    port = strtol(argv[1], NULL, 10);
    if (port < 1 || port > 65535) {
        fprintf(stderr, "坏的端口：%s\n", argv[1]);
        return 1;
    }

    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = on_stop_signal;
    if (sigaction(SIGINT, &sa, NULL) != 0 || sigaction(SIGTERM, &sa, NULL) != 0) {
        perror("sigaction");
        return 1;
    }

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((unsigned short)port);
    if (bind(fd, (struct sockaddr *)&addr, sizeof addr) != 0) {
        perror("bind");
        close(fd);
        return 1;
    }
    if (listen(fd, 4) != 0) {
        perror("listen");
        close(fd);
        return 1;
    }

    while (!g_stop) {
        /* Ctrl-C 会打断 accept，EINTR 回到循环头检查停止标志。 */
        int c = accept(fd, NULL, NULL);
        if (c < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        char buf[4096];
        size_t have = 0;
        for (;;) {
            /* 信号把 read 打断以后回到这里，先看停止标志再决定要不要接着读。 */
            if (g_stop)
                break;
            ssize_t n = read(c, buf + have, sizeof buf - have);
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                break;
            }
            if (n == 0)
                break; /* 对端关了连接，回去等下一个 */
            have += (size_t)n;

            /* 把收到的字节按行切开，一行一条记录。 */
            size_t start = 0;
            for (size_t i = 0; i < have; i++) {
                if (buf[i] != '\n')
                    continue;
                printf("recv %.*s\n", (int)(i - start), buf + start);
                start = i + 1;
            }
            /* 把没凑成整行的尾巴挪回缓冲区开头。 */
            memmove(buf, buf + start, have - start);
            have -= start;
            fflush(stdout);
        }
        close(c);
    }

    close(fd);
    return 0;
}
