#include <stdio.h>
#include <string.h>
#include <math.h>
#include "const.h"
#include "lcd.h"
#include "render.h"
#include "decoder.h"
#include "boot_screen.h"
extern int nb_draw;
void save_ppm(const char*);
static uint8_t f[LNK_RX_BUF_SIZE];
static int check(const char* what, int got, int want)
{ printf("%-34s %s (%d)\n", what, got == want ? "OK " : "ERR", got); return got != want; }
int main(void)
{
    int err = 0;
    lcd_init(); render_init(); decoder_init();
    boot_screen(); save_ppm("boot.ppm");
    printf("boot screen: %d transfers\n", nb_draw);

    // second screen: colours, clear zone, graph, clipping
    uint8_t col[4] = { COL_YELLOW & 0xFF, COL_YELLOW >> 8, COL_BLUE & 0xFF, COL_BLUE >> 8 };
    err |= check("K yellow/blue", decoder_process(f, frame_build(f, 'K', col, 4)), DEC_OK);
    uint8_t clr[8] = { 0, 0, 140, 0, 64, 1, 100, 0 };          // x0 y140 w320 h100
    err |= check("C bottom zone", decoder_process(f, frame_build(f, 'C', clr, 8)), DEC_OK);
    uint8_t g[LNK_GRAPH_MAX_PIX * 6];
    for (int x = 0; x < 320; x++) {
        int y = 190 - (int)(40 * sin(x * 2 * M_PI / 160));
        uint8_t* p = g + x * 6;
        p[0] = x & 0xFF; p[1] = x >> 8; p[2] = y; p[3] = 0; p[4] = COL_RED & 0xFF; p[5] = COL_RED >> 8;
    }
    int len = frame_build(f, 'G', g, sizeof g);
    err |= check("G 320 pixels (padded 1924)", decoder_process(f, LNK_PAD4(len)), DEC_OK);
    uint8_t a[4] = { 250, 0, 150, 0 };
    err |= check("A 250,150", decoder_process(f, frame_build(f, 'A', a, 4)), DEC_OK);
    err |= check("T clipped at right edge", decoder_process(f, frame_build(f, 'T', (const uint8_t*)"Coupé à droite", 15)), DEC_OK);
    uint8_t a2[4] = { 0, 0, 230, 0 };                       // y = 230: bottom clip
    decoder_process(f, frame_build(f, 'A', a2, 4));
    err |= check("T clipped at bottom", decoder_process(f, frame_build(f, 'T', (const uint8_t*)"bas", 3)), DEC_OK);
    // error cases
    err |= check("len 2 -> SHORT", decoder_process(f, 2), DEC_ERR_SHORT);
    len = frame_build(f, 'T', (const uint8_t*)"abcdef", 6);
    err |= check("n > received -> TRUNC", decoder_process(f, len - 2), DEC_ERR_TRUNC);
    uint8_t p5 = 5, p0 = 0;
    err |= check("P 5 -> VALUE", decoder_process(f, frame_build(f, 'P', &p5, 1)), DEC_ERR_VALUE);
    err |= check("P 0 -> VALUE", decoder_process(f, frame_build(f, 'P', &p0, 1)), DEC_ERR_VALUE);
    err |= check("A with n=3 -> LEN", decoder_process(f, frame_build(f, 'A', a, 3)), DEC_ERR_LEN);
    err |= check("G with n=7 -> LEN", decoder_process(f, frame_build(f, 'G', g, 7)), DEC_ERR_LEN);
    err |= check("unknown 'Z' -> UNKNOWN", decoder_process(f, frame_build(f, 'Z', g, 5)), DEC_ERR_UNKNOWN);
    uint8_t bad[3] = { 0xC3, 0x28, 'x' };                       // broken UTF-8
    err |= check("T bad UTF-8 -> '?' shown", decoder_process(f, frame_build(f, 'T', bad, 3)), DEC_OK);
    uint8_t cut[2] = { 'y', 0xC3 };                             // sequence cut at the end
    err |= check("T cut UTF-8", decoder_process(f, frame_build(f, 'T', cut, 2)), DEC_OK);
    save_ppm("test2.ppm");

    // packets of several orders (as display() sends them), padded with zeros
    int nb, o = 0;
    uint8_t k[4] = { COL_GREEN & 0xFF, COL_GREEN >> 8, 0, 0 }, m3 = 3, m4 = 4;
    uint8_t a3[4] = { 4, 0, 150, 0 }, a4[4] = { 4, 0, 176, 0 };
    o += frame_build(f + o, 'K', k, 4);
    o += frame_build(f + o, 'P', &m3, 1);
    o += frame_build(f + o, 'A', a3, 4);
    o += frame_build(f + o, 'T', (const uint8_t*)"x3 é", 5);
    int padded = LNK_PAD4(o);
    memset(f + o, 0, padded - o);
    err |= check("packet K+P+A+T, padded", decoder_process_packet(f, padded, &nb), DEC_OK);
    err |= check("  orders counted", nb, 4);
    o = 0;
    o += frame_build(f + o, 'P', &m4, 1);
    o += frame_build(f + o, 'Z', k, 2);                         // unknown, skipped
    o += frame_build(f + o, 'A', a4, 4);
    o += frame_build(f + o, 'T', (const uint8_t*)"x4", 2);
    err |= check("packet with unknown order", decoder_process_packet(f, o, &nb), DEC_ERR_UNKNOWN);
    err |= check("  orders counted (incl. unknown)", nb, 4);
    o = frame_build(f, 'A', a4, 4);
    o += frame_build(f + o, 'T', (const uint8_t*)"abcdef", 6);
    err |= check("packet, last order truncated", decoder_process_packet(f, o - 3, &nb), DEC_ERR_TRUNC);
    err |= check("  orders counted", nb, 2);
    save_ppm("test3.ppm");
    printf(err ? "\n*** FAILURES ***\n" : "\nall tests passed\n");
    return err;
}
