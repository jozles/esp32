#include <stdint.h>
#include <string.h>
#include "const.h"
#include "decoder.h"
#include "boot_screen.h"

// Builds an order exactly as the Pico does; returns its length.
int frame_build(uint8_t* buf, char cmd, const uint8_t* data, int n)
{
    buf[0] = (uint8_t)cmd;
    buf[1] = n & 0xFF;
    buf[2] = n >> 8;
    if (n) memcpy(buf + LNK_HDR_SIZE, data, n);
    return LNK_HDR_SIZE + n;
}

static uint8_t frame[LNK_HDR_SIZE + LNK_TEXT_MAX];

static void send(char cmd, const uint8_t* data, int n)
{
    decoder_process(frame, frame_build(frame, cmd, data, n));
}

static void pos(int x, int y)
{
    uint8_t d[4] = { x & 0xFF, x >> 8, y & 0xFF, y >> 8 };
    send(LNK_CMD_POS, d, 4);
}

static void text(const char* s) { send(LNK_CMD_TEXT, (const uint8_t*)s, strlen(s)); }

static void font(uint8_t f) { send(LNK_CMD_FONT, &f, 1); }

// Small font (P 0): a full line of 53 characters, then a pictogram, color codes and accents.
static void boot_small_font(void)
{
    static const uint8_t note[3 + 8] = { BOOT_ICON, 8, 8,     // number, width, height
        0x3F,   // ..######
        0x21,   // ..#....#
        0x21,   // ..#....#
        0x21,   // ..#....#
        0x21,   // ..#....#
        0xE7,   // ###..###
        0xE7,   // ###..###
        0x00 }; // ........
    send(LNK_CMD_BITMAP, note, sizeof(note));
    font(LNK_FONT_SMALL);
    pos(0, 184); text("01234567890123456789012345678901234567890123456789012");
    const char line[] = {
        LNK_ICON_MIDDLE, LNK_ICON_CODE(BOOT_ICON), ' ',
        LNK_TXT_FG, LNK_PAL_CODE(LNK_PAL_RED), 'V', 'o', 'l', ' ',
        LNK_TXT_FG, LNK_PAL_CODE(LNK_PAL_YELLOW), LNK_TXT_BG, LNK_PAL_CODE(LNK_PAL_BLUE), '8', '5', ' ', '%',
        LNK_TXT_KCOL, 0 };
    char buf[LNK_TEXT_MAX + 1];
    strcpy(buf, line);
    strcat(buf, " Ré là Où É Ç ÿ € 5°C 2µs x² £ § ♪");
    pos(0, 198); text(buf);
}

// Character set and samples, to check the font on the real screen.
void boot_screen(void)
{
    uint8_t clr[8] = { 0, 0, 0, 0, SCREEN_W & 0xFF, SCREEN_W >> 8, SCREEN_H & 0xFF, SCREEN_H >> 8 };
    uint8_t col[4] = { DEF_FG & 0xFF, DEF_FG >> 8, DEF_BG & 0xFF, DEF_BG >> 8 };
    send(LNK_CMD_COLOR, col, 4);
    send(LNK_CMD_CLEAR, clr, 8);
    font(1);

    uint16_t h=(SCREEN_H-LNK_FONT16_H)/2-LNK_FONT16_H;
    const char* t={"ESP32_TFT_SYNTH\0"};
    pos((SCREEN_W-strlen(t)*LNK_FONT16_W)/2,h);
    text(t);

    t = "v" VERSION " ready";
    pos((SCREEN_W-strlen(t)*LNK_FONT16_W)/2,h+LNK_FONT16_H); 
    text(t);
    /*pos(2, 2);   text("!\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLM");
    pos(2, 22);  text("NOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz");
    pos(2, 42);  text("{|}~");
    pos(2, 62);  text("é è ê ë à â ä î ï ô ö ù û ü ÿ ç  ² ° £ ¤ µ § € ¨ `");
    pos(2, 82);  text("Fréquence : 440,0 Hz  écart 1/4 de ton");
    pos(2, 102); text("Ré#4 Volume 85 %  Mémoire n°12 (été)");
    font(2);
    pos(2, 126); text("Ré 440 Hz  à 85 %");
    pos(2, 162); text("àéèçù §€µ²° £");*/
    boot_small_font();
    font(1);
    pos(2, 218); text("En attente du Pico...");
}
