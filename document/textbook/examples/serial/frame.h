#ifndef FRAME_H
#define FRAME_H

/* 帧固定 6 字节：A5 5A | seq(u8) | value(u16 小端) | check(u8)。
 * check = (seq + value 低字节 + value 高字节) & 0xFF。 */
#define FRAME_SIZE 6

/* 组一帧。seq 和 value 是帧内容，out 必须能装下 FRAME_SIZE 字节。 */
void frame_build(unsigned char seq, unsigned value, unsigned char out[FRAME_SIZE]);

/* 解析器的状态。字段只给 frame.c 内部用，外部不要直接读。 */
struct frame_parser {
    int state;          /* 0 找帧头第一个字节，1 找第二个字节，2 在收剩余 4 字节 */
    unsigned char have; /* 状态 2 下已经收到的字节数 */
    unsigned char seq;
    unsigned char value_lo;
    unsigned char value_hi;
    unsigned char check;
};

void frame_parser_init(struct frame_parser *p);

/* 喂一个字节。
 * 返回 1：解出一帧，*seq 和 *value 带出帧内容。
 * 返回 0：还没凑齐一帧，保持状态等下一个字节。
 * 返回 -1：六个字节收齐了但校验失败，整帧丢弃，状态机回到找帧头。 */
int frame_feed(struct frame_parser *p, unsigned char byte,
               unsigned char *seq, unsigned *value);

#endif
