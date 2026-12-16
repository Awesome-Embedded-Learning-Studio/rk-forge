/*
 * duration.h：把秒数换算成天、时、分、秒。
 */
#ifndef DURATION_H
#define DURATION_H

struct duration {
    long days;
    long hours;
    long minutes;
    long seconds;
};

/* 把秒数（截断到整秒）填进 *out。 */
void duration_from_seconds(double seconds, struct duration *out);

/* 打印成"1 时 1 分 1 秒"或"1 天 2 时 3 分 4 秒"。 */
void duration_print(const struct duration *d);

#endif
