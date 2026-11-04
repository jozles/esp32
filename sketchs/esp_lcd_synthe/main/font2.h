#ifndef FONT2_H
#define FONT2_H
#include <stdint.h>

typedef struct {
    uint16_t cp;        // Unicode code point
    uint8_t  w;         // advance width in pixels
    uint16_t rows[16];  // bit 15 = leftmost pixel
} glyph_t;

const glyph_t* font2_get(uint32_t cp);

#endif
