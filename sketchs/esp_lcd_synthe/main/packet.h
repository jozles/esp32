#ifndef PACKET_H
#define PACKET_H
#include <stdint.h>
#include "const.h"

typedef struct {
    int      state;                 // PKT_ST_...
    uint16_t len, pos;
    uint8_t  sum;
    uint8_t  buf[LNK_PKT_MAX];      // orders of the packet being received
} pkt_parser_t;

void pkt_init(pkt_parser_t* p);
int  pkt_feed(pkt_parser_t* p, uint8_t b);

#endif
