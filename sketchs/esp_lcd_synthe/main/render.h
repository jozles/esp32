#ifndef RENDER_H
#define RENDER_H
#include <stdint.h>

typedef struct {
    uint8_t     kind;       // ITEM_GLYPH6, ITEM_GLYPH16, ITEM_GLYPH32 or ITEM_ICON
    int16_t     w;          // width on the screen (pixels)
    int16_t     top;        // pictogram: first row, from the top of the character cell
    uint16_t    f, b;       // drawing and background colors, already swapped for the screen
    const void* src;        // glyph6_t, glyph_t, glyph32_t or icon_t
} text_item_t;

void render_init(void);
int  render_cell_h(int font);
int  render_text(int x, int y, const uint8_t* s, int n, int font, uint16_t fg, uint16_t bg,
                 int clip_top, int clip_bot, int* err);
void render_fill(int x, int y, int w, int h, uint16_t color);
void render_graph(const uint8_t* data, int nb_pix);
int  render_icon_at(int num, int x, int y, uint16_t fg, uint16_t bg);

#endif
