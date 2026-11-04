#include <stdint.h>
#include "const.h"
#include "packet.h"

void pkt_init(pkt_parser_t* p)
{
    p->state = PKT_ST_SYNC;
}

// Feeds one received byte. Returns the length of the orders now in p->buf (> 0),
// PKT_NONE if more bytes are needed, or a PKT_ERR_ code (packet dropped, waiting for LNK_SYNC).
int pkt_feed(pkt_parser_t* p, uint8_t b)
{
    switch (p->state) {
    case PKT_ST_SYNC:
        if (b == LNK_SYNC) p->state = PKT_ST_LEN_LO;
        return PKT_NONE;
    case PKT_ST_LEN_LO:
        p->len = b;
        p->state = PKT_ST_LEN_HI;
        return PKT_NONE;
    case PKT_ST_LEN_HI:
        p->len |= b << 8;
        if (p->len == 0 || p->len > LNK_PKT_MAX) { p->state = PKT_ST_SYNC; return PKT_ERR_LEN; }
        p->pos = 0; p->sum = 0;
        p->state = PKT_ST_DATA;
        return PKT_NONE;
    case PKT_ST_DATA:
        p->buf[p->pos++] = b;
        p->sum += b;
        if (p->pos == p->len) p->state = PKT_ST_SUM;
        return PKT_NONE;
    default:                                    // PKT_ST_SUM
        p->state = PKT_ST_SYNC;
        return (b == p->sum) ? p->len : PKT_ERR_SUM;
    }
}
