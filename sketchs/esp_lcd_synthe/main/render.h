#ifndef RENDER_H
#define RENDER_H
#include <stdint.h>

void render_init(void);
int  render_text(int x, int y, const uint8_t* s, int n, int scale, uint16_t fg, uint16_t bg, int max_h);
void render_fill(int x, int y, int w, int h, uint16_t colour);
void render_graph(const uint8_t* data, int nb_pix);

#endif
