#include <stdint.h>
#include <stddef.h>
#include "const.h"
#include "font2.h"
#include "font32.h"
#include "icons.h"
#include "lcd.h"
#include "render.h"

static uint16_t* line_buf;                      // text and fill strips
static uint16_t* pix_buf;                       // one cell per graph pixel
static uint16_t* icon_buf;                      // parts of a pictogram outside the text line

void render_init(void)
{
    line_buf = lcd_alloc(LINE_BUF_PIX);
    pix_buf  = lcd_alloc(LNK_GRAPH_MAX_PIX);
    icon_buf = lcd_alloc(ICON_BUF_PIX);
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

// Pixel (r, c) of an item; r: row in the character cell, c: column in the item.
static inline int item_pixel(const text_item_t* it, int r, int c, int scale)
{
    if (it->kind == ITEM_GLYPH16)
        return (((const glyph_t*)it->src)->rows[r / scale] & (0x8000 >> (c / scale))) != 0;
    if (it->kind == ITEM_GLYPH32) {
        int k = scale / 2;                      // size 2: as is, size 4: doubled
        return (((const glyph32_t*)it->src)->rows[r / k] & (0x8000 >> (c / k))) != 0;
    }
    const icon_t* ic = it->src;
    int ir = r - it->top;
    if (ir < 0 || ir >= ic->h) return 0;        // cell not covered by the pictogram: bg
    return icon_pixel(ic, ir, c);
}

// Draws rows [r0, r1) (cell rows) of a pictogram that lie outside the character cell.
static void icon_part(const text_item_t* it, int x, int y, int r0, int r1, int clip_top, int clip_bot,
                      uint16_t f, uint16_t b)
{
    const icon_t* ic = it->src;
    if (y + r0 < clip_top) r0 = clip_top - y;
    if (y + r1 > clip_bot) r1 = clip_bot - y;
    if (y + r0 < 0) r0 = -y;
    if (y + r1 > SCREEN_H) r1 = SCREEN_H - y;
    int w = ic->w;
    if (w > SCREEN_W - x) w = SCREEN_W - x;
    if (r1 <= r0 || w <= 0) return;
    lcd_wait_idle();                            // icon_buf may still be in use
    uint16_t* p = icon_buf;
    for (int r = r0; r < r1; r++)
        for (int c = 0; c < w; c++)
            *p++ = icon_pixel(ic, r - it->top, c) ? f : b;
    lcd_draw(x, y + r0, w, r1 - r0, icon_buf);
}

// Draws the text (with its pictograms) in one transfer for the character line, plus the parts
// of the pictograms above or below it. Everything is clipped to the screen and to the rows
// [clip_top, clip_bot). Returns the new x.
int render_text(int x, int y, const uint8_t* s, int n, int scale, uint16_t fg, uint16_t bg,
                int clip_top, int clip_bot)
{
    text_item_t it[LNK_TEXT_MAX];
    int big = (scale == 2 || scale == 4);       // 16 x 32 font
    int ch = CHAR_H * scale;                    // cell height (the same for both fonts)
    int base = big ? CHAR32_BASE * (scale / 2) : CHAR_BASE * scale;
    int nb = 0, tw = 0, i = 0;
    while (i < n && nb < LNK_TEXT_MAX) {
        uint8_t c = s[i];
        if (c >= LNK_ICON_BOTTOM && c <= LNK_ICON_MIDDLE) {     // pictogram code
            if (i + 1 >= n || !(s[i + 1] & LNK_ICON_FLAG)) { i++; continue; }
            const icon_t* ic = icon_get(s[i + 1] & ~LNK_ICON_FLAG);
            i += 2;
            if (ic == NULL) continue;           // not loaded: nothing drawn
            it[nb].kind = ITEM_ICON;
            it[nb].src = ic;
            it[nb].w = ic->w;
            it[nb].top = (c == LNK_ICON_BOTTOM) ? base - ic->h
                       : (c == LNK_ICON_TOP)    ? 0
                       : (ch - ic->h) / 2;      // odd remainder at the bottom (floor, also when negative)
            if (c == LNK_ICON_MIDDLE && ch - ic->h < 0 && (ch - ic->h) % 2) it[nb].top--;
        } else {
            uint32_t cp = utf8_next(s, n, &i);
            if (big) { it[nb].kind = ITEM_GLYPH32; it[nb].src = font32_get(cp); it[nb].w = CHAR32_W * (scale / 2); }
            else     { it[nb].kind = ITEM_GLYPH16; it[nb].src = font2_get(cp);  it[nb].w = CHAR_W * scale; }
            it[nb].top = 0;
        }
        tw += it[nb].w;
        nb++;
    }
    int new_x = x + tw;
    if (x >= SCREEN_W || nb == 0) return new_x;
    int vis = tw < SCREEN_W - x ? tw : SCREEN_W - x;   // clip right edge
    uint16_t f = SWAP16(fg), b = SWAP16(bg);

    // character line: rows [r0, r1) of the cell
    int r0 = 0, r1 = ch;
    if (y + r0 < clip_top) r0 = clip_top - y;
    if (y + r0 < 0) r0 = -y;
    if (y + r1 > clip_bot) r1 = clip_bot - y;
    if (y + r1 > SCREEN_H) r1 = SCREEN_H - y;
    if (r1 > r0) {
        lcd_wait_idle();                        // line_buf may still be in use
        int lh = r1 - r0, col = 0;
        for (int k = 0; k < nb && col < vis; k++)
            for (int c = 0; c < it[k].w && col < vis; c++, col++) {
                uint16_t* p = line_buf + col;
                for (int r = r0; r < r1; r++, p += vis)
                    *p = item_pixel(&it[k], r, c, scale) ? f : b;
            }
        lcd_draw(x, y + r0, vis, lh, line_buf);
    }

    // parts of the pictograms outside the character line
    int col = 0;
    for (int k = 0; k < nb && col < vis; col += it[k].w, k++) {
        if (it[k].kind != ITEM_ICON) continue;
        const icon_t* ic = it[k].src;
        if (it[k].top < 0) icon_part(&it[k], x + col, y, it[k].top, 0, clip_top, clip_bot, f, b);
        if (it[k].top + ic->h > ch) icon_part(&it[k], x + col, y, ch, it[k].top + ic->h, clip_top, clip_bot, f, b);
    }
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

// Order J: pictogram num with its top-left corner on (x, y), clipped to the screen.
int render_icon_at(int num, int x, int y, uint16_t fg, uint16_t bg)
{
    const icon_t* ic = icon_get(num);
    if (ic == NULL) return DEC_ERR_VALUE;
    text_item_t it = { ITEM_ICON, ic->w, 0, ic };
    icon_part(&it, x, y, 0, ic->h, 0, SCREEN_H, SWAP16(fg), SWAP16(bg));
    return DEC_OK;
}
