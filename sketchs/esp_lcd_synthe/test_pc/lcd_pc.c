// PC stand-in for lcd.c: draws into a framebuffer, saved as PPM.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "const.h"
#include "lcd.h"
uint16_t fb[SCREEN_H][SCREEN_W];
int nb_draw = 0;
void lcd_init(void) {}
uint16_t* lcd_alloc(int n) { return malloc(n * 2); }
void lcd_wait_idle(void) {}
void lcd_draw(int x, int y, int w, int h, const uint16_t* buf)
{
    nb_draw++;
    if (x < 0 || y < 0 || x + w > SCREEN_W || y + h > SCREEN_H) { printf("OUT OF SCREEN %d %d %d %d\n", x, y, w, h); exit(1); }
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) fb[y + r][x + c] = SWAP16(buf[r * w + c]);
}
void save_ppm(const char* name)
{
    FILE* f = fopen(name, "wb");
    fprintf(f, "P6 %d %d 255\n", SCREEN_W, SCREEN_H);
    for (int y = 0; y < SCREEN_H; y++) for (int x = 0; x < SCREEN_W; x++) {
        uint16_t c = fb[y][x];
        fputc((c >> 8) & 0xF8, f); fputc((c >> 3) & 0xFC, f); fputc((c << 3) & 0xF8, f);
    }
    fclose(f);
}
