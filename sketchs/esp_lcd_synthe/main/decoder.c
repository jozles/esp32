#include <stdint.h>
#include "const.h"
#include "render.h"
#include "scroll.h"
#include "icons.h"
#include "decoder.h"

static int      cur_x, cur_y, font;
static uint16_t fg, bg;

static int rd16(const uint8_t* p) { return p[0] | (p[1] << 8); }

void decoder_init(void)
{
    cur_x = 0; cur_y = 0; font = 1;
    fg = DEF_FG; bg = DEF_BG;
}

// buf: one order as received; len: received length (may include padding)
int decoder_process(const uint8_t* buf, int len)
{
    if (len < LNK_HDR_SIZE) return DEC_ERR_SHORT;
    char cmd = (char)buf[0];
    int n = rd16(buf + 1);
    const uint8_t* d = buf + LNK_HDR_SIZE;
    if (LNK_HDR_SIZE + n > len) return DEC_ERR_TRUNC;

    switch (cmd) {
    case LNK_CMD_TEXT: {
        if (n > LNK_TEXT_MAX) return DEC_ERR_LEN;
        int err;
        cur_x = render_text(cur_x, cur_y, d, n, font, fg, bg, 0, SCREEN_H, &err);
        return err;
    }
    case LNK_CMD_FONT:
        if (n != 1) return DEC_ERR_LEN;
        if (d[0] > LNK_FONT_MAX) return DEC_ERR_VALUE;  // 0: small font, 1..4: larger ones
        font = d[0];
        return DEC_OK;
    case LNK_CMD_POS:
        if (n != 4) return DEC_ERR_LEN;
        cur_x = rd16(d); cur_y = rd16(d + 2);
        return DEC_OK;
    case LNK_CMD_CLEAR:
        if (n != 8) return DEC_ERR_LEN;
        render_fill(rd16(d), rd16(d + 2), rd16(d + 4), rd16(d + 6), bg);
        return DEC_OK;
    case LNK_CMD_COLOR:
        if (n != 4) return DEC_ERR_LEN;
        fg = rd16(d); bg = rd16(d + 2);
        return DEC_OK;
    case LNK_CMD_GRAPH:
        if (n % LNK_GRAPH_PIX_SIZE || n / LNK_GRAPH_PIX_SIZE > LNK_GRAPH_MAX_PIX) return DEC_ERR_LEN;
        render_graph(d, n / LNK_GRAPH_PIX_SIZE);
        return DEC_OK;
    case LNK_CMD_ZONE:
        if (n != 4) return DEC_ERR_LEN;
        return scroll_zone(rd16(d), d[2], d[3], bg);
    case LNK_CMD_UP:
    case LNK_CMD_DOWN:
        if (n > LNK_TEXT_MAX) return DEC_ERR_LEN;
        return scroll_push(cmd == LNK_CMD_UP, d, n, font, fg, bg);
    case LNK_CMD_BITMAP:
        return icon_load(d, n);
    case LNK_CMD_ICON_AT:
        if (n != 5) return DEC_ERR_LEN;
        return render_icon_at(d[0], rd16(d + 1), rd16(d + 3), fg, bg);
    default:
        return DEC_ERR_UNKNOWN;
    }
}

// A packet holds one or more orders; a 0 byte (padding) ends it.
// Returns DEC_OK or the first error met; nb_orders receives the count.
int decoder_process_packet(const uint8_t* buf, int len, int* nb_orders)
{
    int off = 0, first_err = DEC_OK, nb = 0;
    while (off < len && buf[off] != 0) {
        int r = decoder_process(buf + off, len - off);
        nb++;
        if (r != DEC_OK && first_err == DEC_OK) first_err = r;
        if (r == DEC_ERR_SHORT || r == DEC_ERR_TRUNC) break;     // length unusable: stop here
        off += LNK_HDR_SIZE + (buf[off + 1] | (buf[off + 2] << 8));
    }
    *nb_orders = nb;
    return first_err;
}
