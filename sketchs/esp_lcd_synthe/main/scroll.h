#ifndef SCROLL_H
#define SCROLL_H
#include <stdint.h>
#include "const.h"

typedef struct {
    uint8_t  text[LNK_TEXT_MAX];    // UTF-8, as received
    uint8_t  len;
    uint8_t  font;                  // P value 0..4
    uint16_t fg, bg;
} scroll_line_t;

int scroll_zone(int y, int nb_lines, int pitch, uint16_t bg);
int scroll_push(int up, const uint8_t* s, int n, int font, uint16_t fg, uint16_t bg);

#endif
