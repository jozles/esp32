#ifndef FONT6_H
#define FONT6_H
#include <stdint.h>
#include "protocole.h"

typedef struct {
    uint16_t cp;                    // Unicode code point
    uint8_t  rows[LNK_FONT6_H];     // bit 7 = leftmost pixel
} glyph6_t;

const glyph6_t* font6_get(uint32_t cp);

#endif
