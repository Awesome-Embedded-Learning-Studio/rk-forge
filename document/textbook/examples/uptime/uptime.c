/*
 * uptime.c：读出开机时长，换算成天、时、分、秒。
 *
 * 用法：
 *   ./uptime            读 /proc/uptime 的第一列，也就是开机到现在的秒数
 *   ./uptime 3661       不读文件，直接换算给定的秒数
 *
 * 环境变量 UPTIME_FILE 可以换成别的文件，给测试用。不设就是 /proc/uptime。
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define UPTIME_PATH "/proc/uptime"

/* 把秒数换算后打印出来。 */
static void print_duration(double seconds)
{
    long total = (long)seconds;
    long days = total / 86400;
    long hours = (total % 86400) / 3600;
    long minutes = (total % 3600) / 60;
    long secs = total % 60;

    if (days > 0)
        printf("%ld 天 %ld 时 %ld 分 %ld 秒\n", days, hours, minutes, secs);
    else
        printf("%ld 时 %ld 分 %ld 秒\n", hours, minutes, secs);
}

/*
 * 从一段文本的开头取出秒数。成功返回 0 并写入 *out。
 * 失败返回 -1，原因已经打到标准错误上。
 */
static int parse_seconds(const char *text, double *out)
{
    char *end;
    double value;

    errno = 0;
    value = strtod(text, &end);
    if (end == text || errno == ERANGE || !(value < (double)LONG_MAX + 1.0)) {
        fprintf(stderr, "第一列不是数字：%s\n", text);
        return -1;
    }
    /* 第一列后面只能跟空白或行尾，别的都算写坏。 */
    if (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\n') {
        fprintf(stderr, "第一列后面有意外的字符：%s\n", text);
        return -1;
    }
    if (value < 0) {
        fprintf(stderr, "开机时长不能是负数：%s\n", text);
        return -1;
    }
    *out = value;
    return 0;
}

int main(int argc, char *argv[])
{
    const char *path;
    char line[128];
    char *newline;
    double seconds;
    FILE *fp;

    /* 给了参数就把参数当秒数，不读文件。 */
    if (argc > 1) {
        if (parse_seconds(argv[1], &seconds) < 0)
            return 1;
        print_duration(seconds);
        return 0;
    }

    path = getenv("UPTIME_FILE");
    if (path == NULL)
        path = UPTIME_PATH;

    fp = fopen(path, "r");
    if (fp == NULL) {
        fprintf(stderr, "打不开 %s：%s\n", path, strerror(errno));
        return 1;
    }

    if (fgets(line, sizeof(line), fp) == NULL) {
        fprintf(stderr, "%s 里没有内容\n", path);
        fclose(fp);
        return 1;
    }
    fclose(fp);

    /* 去掉行尾换行，再把读到的原文打出来，方便和换算结果对照。 */
    newline = strchr(line, '\n');
    if (newline != NULL)
        *newline = '\0';
    printf("读到：%s\n", line);

    if (parse_seconds(line, &seconds) < 0)
        return 1;
    print_duration(seconds);
    return 0;
}
