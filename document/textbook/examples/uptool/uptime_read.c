/*
 * uptime_read.c：两个版本的"读一行"实现。
 *
 * uptime_read_stdio 用 C 标准库，fgets 自己处理了分批到达的字节。
 * uptime_read_raw 直接调 Linux 的 read，一次调用可能只带回半行，
 * 所以要循环读，这也是本章正文要演示的那件事。
 */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "uptime_read.h"

/*
 * 从原文里取出第一列的秒数，写进 sample->seconds。
 * 成功返回 0，失败返回 -1，原因已经打到标准错误上。
 */
int uptime_parse_text(struct uptime_sample *sample)
{
    char *end;
    double value;

    errno = 0;
    value = strtod(sample->raw, &end);
    if (end == sample->raw || errno == ERANGE || !(value < (double)LONG_MAX + 1.0)) {
        fprintf(stderr, "第一列不是数字：%s\n", sample->raw);
        return -1;
    }
    /* 第一列后面只能跟空白或行尾，别的都算写坏。 */
    if (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\r') {
        fprintf(stderr, "第一列后面有意外的字符：%s\n", sample->raw);
        return -1;
    }
    if (value < 0) {
        fprintf(stderr, "开机时长不能是负数：%s\n", sample->raw);
        return -1;
    }
    sample->seconds = value;
    return 0;
}

int uptime_read_stdio(const char *path, struct uptime_sample *sample)
{
    FILE *fp;

    fp = fopen(path, "r");
    if (fp == NULL) {
        fprintf(stderr, "打不开 %s：%s\n", path, strerror(errno));
        return -1;
    }
    if (fgets(sample->raw, sizeof(sample->raw), fp) == NULL) {
        fprintf(stderr, "%s 里没有内容\n", path);
        fclose(fp);
        return -1;
    }
    fclose(fp);

    /* fgets 把行尾换行也带进来了，去掉它。解析由调用方接手。 */
    sample->raw[strcspn(sample->raw, "\n")] = '\0';
    sample->seconds = 0.0;
    return 0;
}

int uptime_read_raw(const char *path, struct uptime_sample *sample)
{
    int fd;
    size_t used = 0;
    int end_of_line = 0;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "打不开 %s：%s\n", path, strerror(errno));
        return -1;
    }

    /*
     * read 一次带回的字节数由内核说了算，可能只有几个字节，
     * 也可能一次带回一整块。循环读，直到遇到换行或者文件结束。
     */
    while (!end_of_line) {
        char buf[64];
        ssize_t n = read(fd, buf, sizeof(buf));

        if (n < 0) {
            fprintf(stderr, "读 %s 失败：%s\n", path, strerror(errno));
            close(fd);
            return -1;
        }
        if (n == 0)
            break;              /* 读到文件末尾，手里的内容就是最后一行 */

        for (ssize_t i = 0; i < n; i++) {
            if (buf[i] == '\n') {
                end_of_line = 1;
                break;
            }
            if (used + 1 < sizeof(sample->raw))
                sample->raw[used++] = buf[i];
        }
    }
    close(fd);

    if (used == 0) {
        fprintf(stderr, "%s 里没有内容\n", path);
        return -1;
    }
    sample->raw[used] = '\0';
    sample->seconds = 0.0;
    return 0;
}
