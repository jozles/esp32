#include <stdint.h>
#include "const.h"
#include "font2.h"
#include "lcd.h"
#include "render.h"

static uint16_t* line_buf;                      // text and fill strips
static uint16_t* pix_buf;                       // one cell per graph pixel

void render_init(void)
{
    line_buf = lcd_alloc(LINE_BUF_PIX);
    pix_buf  = lcd_alloc(LNK_GRAPH_MAX_PIX);
}

// Decodes one UTF-8 character; invalid sequences give FONT_REPLACE.
static uint32_t utf8_next(const uint8_t* s, int n, int* i)
{
    uint8_t c = s[*i];
    int extra;
    uint32_t cp;
    if (c < 0x80)              { (*i)++; return c; }
    else if ((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; }
    else                       { (*i)++; return FONT_REPLACE; }
    if (*i + extra >= n) { *i = n; return FONT_REPLACE; }   // sequence cut off
    for (int k = 1; k <= extra; k++) {
        uint8_t b = s[*i + k];
        if ((b & 0xC0) != 0x80) { (*i)++; return FONT_REPLACE; }
        cp = (cp << 6) | (b & 0x3F);
    }
    *i += extra + 1;
    return cp;
}

// Draws the text in one transfer, clipped to the screen and to max_h rows; returns the new x.
int render_text(int x, int y, const uint8_t* s, int n, int scale, uint16_t fg, uint16_t bg, int max_h)
{
    const glyph_t* g[LNK_TEXT_MAX];
    int nb = 0, tw = 0, i = 0;
    if (x >= SCREEN_W || y >= SCREEN_H) return x;
    while (i < n && nb < LNK_TEXT_MAX) {
        g[nb] = font2_get(utf8_next(s, n, &i));
        tw += g[nb]->w * scale;
        nb++;
    }
    int new_x = x + tw;
    if (tw > SCREEN_W - x) tw = SCREEN_W - x;   // clip right edge
    int h = CHAR_H * scale;
    if (h > SCREEN_H - y) h = SCREEN_H - y;     // clip bottom edge
    if (h > max_h) h = max_h;
    if (tw <= 0 || h <= 0) return new_x;

    uint16_t f = SWAP16(fg), b = SWAP16(bg);
    lcd_wait_idle();                            // line_buf may still be in use
    int col = 0;
    for (int k = 0; k < nb && col < tw; k++) {
        int gw = g[k]->w * scale;
        for (int c = 0; c < gw && col < tw; c++, col++) {
            uint16_t mask = 0x8000 >> (c / scale);
            uint16_t* p = line_buf + col;
            for (int r = 0; r < h; r++, p += tw)
                *p = (g[k]->rows[r / scale] & mask) ? f : b;
        }
    }
    lcd_draw(x, y, tw, h, line_buf);
    return new_x;
}

void render_fill(int x, int y, int w, int h, uint16_t colour)
{
    if (x >= SCREEN_W || y >= SCREEN_H) return;
    if (w > SCREEN_W - x) w = SCREEN_W - x;
    if (h > SCREEN_H - y) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;
    int strip = LINE_BUF_PIX / w;               // rows per transfer
    if (strip > h) strip = h;
    uint16_t c = SWAP16(colour);
    lcd_wait_idle();
    for (int i = 0; i < w * strip; i++) line_buf[i] = c;
    for (int r = 0; r < h; r += strip) {        // same content: no wait between strips
        int hh = (h - r < strip) ? h - r : strip;
        lcd_draw(x, y + r, w, hh, line_buf);
    }
}

// data: nb_pix groups of x, y, colour (2 bytes each, low byte first)
void render_graph(const uint8_t* data, int nb_pix)
{
    lcd_wait_idle();
    for (int i = 0; i < nb_pix; i++, data += LNK_GRAPH_PIX_SIZE) {
        int x = data[0] | (data[1] << 8);
        int y = data[2] | (data[3] << 8);
        uint16_t c = data[4] | (data[5] << 8);
        if (x >= SCREEN_W || y >= SCREEN_H) continue;
        pix_buf[i] = SWAP16(c);
        lcd_draw(x, y, 1, 1, &pix_buf[i]);
    }
}
