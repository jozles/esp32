#ifndef FONT32_H
#define FONT32_H
#include <stdint.h>

typedef struct {
    uint16_t cp;        // Unicode code point
    uint16_t rows[32];  // bit 15 = leftmost pixel; width 16
} glyph32_t;

const glyph32_t* font32_get(uint32_t cp);

#endif
