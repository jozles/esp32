#ifndef ICONS_H
#define ICONS_H
#include <stdint.h>

typedef struct {
    uint8_t  w, h;      // size in pixels
    uint8_t* bits;      // h rows of (w + 7) / 8 bytes, leftmost pixel in bit 7; NULL: not loaded
} icon_t;

int           icon_load(const uint8_t* d, int n);
const icon_t* icon_get(int num);
int           icon_pixel(const icon_t* ic, int r, int c);

#endif
