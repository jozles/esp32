#include <stdint.h>
#include <string.h>
#include "const.h"
#include "render.h"
#include "scroll.h"

// The screen cannot scroll vertically in landscape: the zone keeps the text of its lines
// and redraws them all, shifted by one line, at each U or D order.
static scroll_line_t lines[LNK_SCROLL_MAX_LINES];  // ring: lines[first] is the top line
static int zone_y, zone_nb = 0, zone_pitch, first;

int scroll_zone(int y, int nb_lines, int pitch, uint16_t bg)
{
    if (nb_lines < 1 || nb_lines > LNK_SCROLL_MAX_LINES || pitch < 1 || y + nb_lines * pitch > SCREEN_H)
        return DEC_ERR_VALUE;
    zone_y = y; zone_nb = nb_lines; zone_pitch = pitch; first = 0;
    for (int i = 0; i < nb_lines; i++) {
        lines[i].len = 0; lines[i].scale = 1; lines[i].fg = bg; lines[i].bg = bg;
    }
    render_fill(0, y, SCREEN_W, nb_lines * pitch, bg);
    return DEC_OK;
}

// Line i of the zone (0 = top), over the full width and the full pitch.
static void draw_line(int i)
{
    const scroll_line_t* l = &lines[(first + i) % zone_nb];
    int y = zone_y + i * zone_pitch;
    int h = CHAR_H * l->scale;
    if (h > zone_pitch) h = zone_pitch;
    if (h < zone_pitch) render_fill(0, y + h, SCREEN_W, zone_pitch - h, l->bg); // gap below it (before
                                                                                // the text: a pictogram may go into it)
    int x = render_text(0, y, l->text, l->len, l->scale, l->fg, l->bg, y, y + zone_pitch);
    if (x < SCREEN_W) render_fill(x, y, SCREEN_W - x, h, l->bg);               // rest of the line
}

int scroll_push(int up, const uint8_t* s, int n, int scale, uint16_t fg, uint16_t bg)
{
    if (zone_nb == 0) return DEC_ERR_VALUE;         // no zone defined yet
    int slot;
    if (up) {                                       // the top line goes, its slot becomes the bottom
        slot = first;
        first = (first + 1) % zone_nb;
    } else {                                        // the bottom line goes, its slot becomes the top
        first = (first + zone_nb - 1) % zone_nb;
        slot = first;
    }
    scroll_line_t* l = &lines[slot];
    memcpy(l->text, s, n);
    l->len = n; l->scale = scale; l->fg = fg; l->bg = bg;
    for (int i = 0; i < zone_nb; i++) draw_line(i);
    return DEC_OK;
}
