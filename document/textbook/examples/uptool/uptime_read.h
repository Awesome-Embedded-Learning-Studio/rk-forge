/*
 * uptime_read.h：从文件里读出一行开机时长。
 *
 * 一个采样就是一行文本加换算好的秒数。两个读取函数分别演示
 * C 标准库的 fopen/fgets 和 Linux 的 open/read 两种写法。
 */
#ifndef UPTIME_READ_H
#define UPTIME_READ_H

#define UPTIME_SAMPLE_RAW_MAX 128

/* 一次采样：raw 是文件里读到的原文（已去掉行尾换行），seconds 是换算结果。 */
struct uptime_sample {
    char raw[UPTIME_SAMPLE_RAW_MAX];
    double seconds;
};

/*
 * 用 C 标准库（fopen/fgets）读文件的第一行。
 * 成功返回 0，失败返回 -1，原因已经打到标准错误上。
 */
int uptime_read_stdio(const char *path, struct uptime_sample *sample);

/*
 * 用 Linux 接口（open/read）读文件的第一行。
 * read 一次不一定能读完整行，这里循环读到换行或文件结束为止。
 * 成功返回 0，失败返回 -1，原因已经打到标准错误上。
 */
int uptime_read_raw(const char *path, struct uptime_sample *sample);

/*
 * 解析 sample->raw 的第一列，结果写进 sample->seconds。
 * 读取函数只负责把原文放进采样，解析由调用方在读完之后做。
 * 成功返回 0，失败返回 -1，原因已经打到标准错误上。
 */
int uptime_parse_text(struct uptime_sample *sample);

#endif
