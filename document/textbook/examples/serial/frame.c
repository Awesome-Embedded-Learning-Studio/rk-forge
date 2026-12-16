#include "frame.h"

#define FRAME_HEAD0 0xA5
#define FRAME_HEAD1 0x5A

/* 状态机的三个状态。 */
#define ST_HEAD0 0
#define ST_HEAD1 1
#define ST_BODY  2

void frame_build(unsigned char seq, unsigned value, unsigned char out[FRAME_SIZE])
{
    unsigned char lo = (unsigned char)(value & 0xFF);
    unsigned char hi = (unsigned char)((value >> 8) & 0xFF);

    out[0] = FRAME_HEAD0;
    out[1] = FRAME_HEAD1;
    out[2] = seq;
    out[3] = lo;
    out[4] = hi;
    out[5] = (unsigned char)((seq + lo + hi) & 0xFF);
}

void frame_parser_init(struct frame_parser *p)
{
    p->state = ST_HEAD0;
    p->have = 0;
    p->seq = 0;
    p->value_lo = 0;
    p->value_hi = 0;
    p->check = 0;
}

/* 状态 2 下收到一个正文字节，存进对应位置。 */
static void body_store(struct frame_parser *p, unsigned char byte)
{
    switch (p->have) {
    case 0: p->seq = byte; break;
    case 1: p->value_lo = byte; break;
    case 2: p->value_hi = byte; break;
    case 3: p->check = byte; break;
    }
    p->have++;
}

int frame_feed(struct frame_parser *p, unsigned char byte,
               unsigned char *seq, unsigned *value)
{
    if (p->state == ST_HEAD0) {
        if (byte == FRAME_HEAD0)
            p->state = ST_HEAD1;
        return 0;
    }

    if (p->state == ST_HEAD1) {
        if (byte == FRAME_HEAD1) {
            p->state = ST_BODY;
            p->have = 0;
        } else if (byte != FRAME_HEAD0) {
            /* 第二个字节不是 5A，回到找帧头。若它本身是 A5，保持等 5A。 */
            p->state = ST_HEAD0;
        }
        return 0;
    }

    /* 状态 2：收 seq、value 两个字节和校验字节，共 4 个。 */
    body_store(p, byte);
    if (p->have < 4)
        return 0;

    /* 六个字节齐了，算校验。 */
    p->state = ST_HEAD0;
    p->have = 0;
    if (p->check == (unsigned char)((p->seq + p->value_lo + p->value_hi) & 0xFF)) {
        *seq = p->seq;
        *value = (unsigned)p->value_lo | ((unsigned)p->value_hi << 8);
        return 1;
    }
    return -1;
}
