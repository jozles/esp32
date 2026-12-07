#include <stdint.h>
#include <stddef.h>
#include "const.h"
#include "font6.h"
#include "font2.h"
#include "font32.h"
#include "icons.h"
#include "lcd.h"
#include "render.h"

static uint16_t* line_buf;                      // text and fill strips
static uint16_t* pix_buf;                       // one cell per graph pixel
static uint16_t* icon_buf;                      // parts of a pictogram outside the text line

static const uint16_t palette[LNK_PAL_NB] = LNK_PALETTE_INIT;

void render_init(void)
{
    line_buf = lcd_alloc(LINE_BUF_PIX);
    pix_buf  = lcd_alloc(LNK_GRAPH_MAX_PIX);
    icon_buf = lcd_alloc(ICON_BUF_PIX);
}

// Height of the character cell of a font (P value 0..4).
int render_cell_h(int font)
{
    return font == LNK_FONT_SMALL ? LNK_FONT6_H : LNK_FONT16_H * font;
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
static inline int item_pixel(const text_item_t* it, int r, int c, int font)
{
    switch (it->kind) {
    case ITEM_GLYPH6:
        return (((const glyph6_t*)it->src)->rows[r] & (0x80 >> c)) != 0;
    case ITEM_GLYPH16:
        return (((const glyph_t*)it->src)->rows[r / font] & (0x8000 >> (c / font))) != 0;
    case ITEM_GLYPH32: {
        int k = font / 2;                       // font 2: as is, font 4: doubled
        return (((const glyph32_t*)it->src)->rows[r / k] & (0x8000 >> (c / k))) != 0;
    }
    default: {
        const icon_t* ic = it->src;
        int ir = r - it->top;
        if (ir < 0 || ir >= ic->h) return 0;    // cell not covered by the pictogram: bg
        return icon_pixel(ic, ir, c);
    }
    }
}

// Draws rows [r0, r1) (cell rows) of a pictogram that lie outside the character cell.
static void icon_part(const text_item_t* it, int x, int y, int r0, int r1, int clip_top, int clip_bot)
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
            *p++ = icon_pixel(ic, r - it->top, c) ? it->f : it->b;
    lcd_draw(x, y + r0, w, r1 - r0, icon_buf);
}

// Reads the byte that follows a pictogram or color code at s[i]: its value without the high
// bit, or -1 (code at the end of the text, or followed by a byte lower than 0x80).
static int code_param(const uint8_t* s, int n, int i)
{
    if (i + 1 >= n || !(s[i + 1] & 0x80)) return -1;
    return s[i + 1] & 0x7F;
}

// Draws the text (with its pictograms and color codes) in one transfer for the character line,
// plus the parts of the pictograms above or below it. Everything is clipped to the screen and
// to the rows [clip_top, clip_bot). font: P value 0..4. *err: DEC_OK, or DEC_ERR_VALUE for a
// wrong code in the text (the text is drawn anyway). Returns the new x.
int render_text(int x, int y, const uint8_t* s, int n, int font, uint16_t fg, uint16_t bg,
                int clip_top, int clip_bot, int* err)
{
    text_item_t it[LNK_TEXT_MAX];
    int small = (font == LNK_FONT_SMALL);
    int big = (font == 2 || font == 4);         // 16 x 32 font
    int ch = render_cell_h(font);
    int base = small ? LNK_FONT6_BASE : big ? LNK_FONT32_BASE * (font / 2) : LNK_FONT16_BASE * font;
    uint16_t kf = SWAP16(fg), kb = SWAP16(bg);  // colors set by K
    uint16_t f = kf, b = kb;                    // current colors
    int nb = 0, tw = 0, i = 0;
    *err = DEC_OK;
    while (i < n && nb < LNK_TEXT_MAX) {
        uint8_t c = s[i];
        if (c == LNK_TXT_FG || c == LNK_TXT_BG) {               // color code
            int p = code_param(s, n, i);
            if (p < 0 || p >= LNK_PAL_NB) { *err = DEC_ERR_VALUE; i += (p < 0) ? 1 : 2; continue; }
            if (c == LNK_TXT_FG) f = SWAP16(palette[p]); else b = SWAP16(palette[p]);
            i += 2;
            continue;
        }
        if (c == LNK_TXT_KCOL) { f = kf; b = kb; i++; continue; }
        if (c >= LNK_ICON_BOTTOM && c <= LNK_ICON_MIDDLE) {     // pictogram code
            int p = code_param(s, n, i);
            if (p < 0) { *err = DEC_ERR_VALUE; i++; continue; }
            const icon_t* ic = icon_get(p);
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
            if (small)    { it[nb].kind = ITEM_GLYPH6;  it[nb].src = font6_get(cp);  it[nb].w = LNK_FONT6_W; }
            else if (big) { it[nb].kind = ITEM_GLYPH32; it[nb].src = font32_get(cp); it[nb].w = LNK_FONT32_W * (font / 2); }
            else          { it[nb].kind = ITEM_GLYPH16; it[nb].src = font2_get(cp);  it[nb].w = LNK_FONT16_W * font; }
            it[nb].top = 0;
        }
        it[nb].f = f;
        it[nb].b = b;
        tw += it[nb].w;
        nb++;
    }
    int new_x = x + tw;
    if (x >= SCREEN_W || nb == 0) return new_x;
    int vis = tw < SCREEN_W - x ? tw : SCREEN_W - x;   // clip right edge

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
                    *p = item_pixel(&it[k], r, c, font) ? it[k].f : it[k].b;
            }
        lcd_draw(x, y + r0, vis, lh, line_buf);
    }

    // parts of the pictograms outside the character line
    int col = 0;
    for (int k = 0; k < nb && col < vis; col += it[k].w, k++) {
        if (it[k].kind != ITEM_ICON) continue;
        const icon_t* ic = it[k].src;
        if (it[k].top < 0) icon_part(&it[k], x + col, y, it[k].top, 0, clip_top, clip_bot);
        if (it[k].top + ic->h > ch) icon_part(&it[k], x + col, y, ch, it[k].top + ic->h, clip_top, clip_bot);
    }
    return new_x;
}

void render_fill(int x, int y, int w, int h, uint16_t color)
{
    if (x >= SCREEN_W || y >= SCREEN_H) return;
    if (w > SCREEN_W - x) w = SCREEN_W - x;
    if (h > SCREEN_H - y) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;
    int strip = LINE_BUF_PIX / w;               // rows per transfer
    if (strip > h) strip = h;
    uint16_t c = SWAP16(color);
    lcd_wait_idle();
    for (int i = 0; i < w * strip; i++) line_buf[i] = c;
    for (int r = 0; r < h; r += strip) {        // same content: no wait between strips
        int hh = (h - r < strip) ? h - r : strip;
        lcd_draw(x, y + r, w, hh, line_buf);
    }
}

// data: nb_pix groups of x, y, color (2 bytes each, low byte first)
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
    text_item_t it = { ITEM_ICON, ic->w, 0, SWAP16(fg), SWAP16(bg), ic };
    icon_part(&it, x, y, 0, ic->h, 0, SCREEN_H);
    return DEC_OK;
}
