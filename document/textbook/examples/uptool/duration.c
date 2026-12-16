/*
 * duration.c：时间换算与打印，和"怎么读文件"没有关系。
 */
#include <stdio.h>

#include "duration.h"

void duration_from_seconds(double seconds, struct duration *out)
{
    long total = (long)seconds;

    out->days = total / 86400;
    out->hours = (total % 86400) / 3600;
    out->minutes = (total % 3600) / 60;
    out->seconds = total % 60;
}

void duration_print(const struct duration *d)
{
    if (d->days > 0)
        printf("%ld 天 %ld 时 %ld 分 %ld 秒\n",
               d->days, d->hours, d->minutes, d->seconds);
    else
        printf("%ld 时 %ld 分 %ld 秒\n", d->hours, d->minutes, d->seconds);
}
