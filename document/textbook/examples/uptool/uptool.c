/*
 * uptool.c：main 与命令行参数解析。
 *
 * 用法：
 *   ./uptool                  读 /proc/uptime（可用环境变量 UPTIME_FILE 换文件）
 *   ./uptool 3661             不读文件，直接换算给定的秒数
 *   ./uptool --file PATH      读 PATH 的第一列
 *   ./uptool --raw            用 open/read 版本读，一次 read 可能带不回一整行
 *   ./uptool --raw --file PATH
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duration.h"
#include "uptime_read.h"

#define UPTIME_PATH "/proc/uptime"

static void print_usage(void)
{
    fprintf(stderr,
            "用法：uptool [SECONDS | --file PATH | --raw [--file PATH]]\n");
}

/*
 * 命令行直接给了秒数：把它装进一次采样，走和读文件同一条解析路径。
 * 失败返回 -1，原因已经打到标准错误上。
 */
static int print_fixed_seconds(const char *text)
{
    struct uptime_sample sample;
    struct duration d;

    strncpy(sample.raw, text, sizeof(sample.raw) - 1);
    sample.raw[sizeof(sample.raw) - 1] = '\0';
    if (uptime_parse_text(&sample) < 0)
        return -1;
    duration_from_seconds(sample.seconds, &d);
    duration_print(&d);
    return 0;
}

int main(int argc, char *argv[])
{
    const char *path = NULL;
    int use_raw = 0;
    int i;
    struct uptime_sample sample;
    struct duration d;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--raw") == 0) {
            use_raw = 1;
        } else if (strcmp(argv[i], "--file") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "--file 后面要跟一个路径\n");
                print_usage();
                return 1;
            }
            path = argv[++i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "不认识的选项：%s\n", argv[i]);
            print_usage();
            return 1;
        } else if (i == 1) {
            /* 第一个不带横线的参数当秒数，不读文件。 */
            if (print_fixed_seconds(argv[i]) < 0)
                return 1;
            return 0;
        } else {
            fprintf(stderr, "多余的参数：%s\n", argv[i]);
            print_usage();
            return 1;
        }
    }

    if (path == NULL) {
        path = getenv("UPTIME_FILE");
        if (path == NULL)
            path = UPTIME_PATH;
    }

    int status;

    if (use_raw)
        status = uptime_read_raw(path, &sample);
    else
        status = uptime_read_stdio(path, &sample);
    if (status < 0)
        return 1;

    printf("读到：%s\n", sample.raw);
    if (uptime_parse_text(&sample) < 0)
        return 1;
    duration_from_seconds(sample.seconds, &d);
    duration_print(&d);
    return 0;
}
