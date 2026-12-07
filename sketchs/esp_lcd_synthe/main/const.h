#ifndef CONST_H
#define CONST_H

#include "protocole.h"                  // link, orders, fonts, palette, error codes

#define VERSION "1.2"

// ---------- Screen (landscape) ----------
#define SCREEN_W            LNK_SCREEN_W
#define SCREEN_H            LNK_SCREEN_H

// ---------- LCD ST7789 on SPI2 (HSPI native pins) ----------
#define LCD_HOST            SPI2_HOST
#define LCD_PIN_SCLK        14
#define LCD_PIN_MOSI        13
#define LCD_PIN_CS          15
#define LCD_PIN_DC          2
#define LCD_PIN_RST         (-1)        // reset tied to the ESP32 reset
#define LCD_PIN_BL          21          // backlight, on when high
#define LCD_SPI_FREQ        (40 * 1000 * 1000)  // lower to 27 MHz if the picture is corrupted
#define LCD_SPI_MODE        3
#define LCD_TRANS_DEPTH     10
#define LCD_MAX_PENDING     1000        // transfers queued before waiting
#define LCD_INVERT          0           // TFT_INVERSION_OFF
#define LCD_SWAP_XY         1           // landscape
#define LCD_MIRROR_X        0           // change these two if the picture is mirrored
#define LCD_MIRROR_Y        1

// ---------- Link from the Pico (pins, speed, delays and format in protocole.h) ----------
#define LNK_UART_NUM        UART_NUM_2
#define LNK_UART_RXBUF      8192        // driver reception memory (bytes)

// Packet parser states and results
#define PKT_ST_SYNC         0
#define PKT_ST_LEN_LO       1
#define PKT_ST_LEN_HI       2
#define PKT_ST_DATA         3
#define PKT_ST_SUM          4
#define PKT_NONE            0           // more bytes needed
#define PKT_ERR_LEN         (-1)        // length 0 or too large
#define PKT_ERR_SUM         (-2)        // wrong sum

// ---------- Fonts (cell sizes in protocole.h) ----------
#define FONT_FIRST          32
#define FONT_LAST           126
#define FONT_REPLACE        '?'         // shown for characters not in the font

// ---------- Drawing buffer: full width, largest cell height (font 4: 64 rows) ----------
#define LINE_BUF_PIX        (SCREEN_W * LNK_FONT32_H * 2)
#define ICON_BUF_PIX        (LNK_ICON_MAX_BYTES * 8)    // parts of a pictogram outside the text line

// ---------- Kinds of items in a text line ----------
#define ITEM_GLYPH16        0           // 8 x 16 character (fonts 1 and 3)
#define ITEM_GLYPH32        1           // 16 x 32 character (fonts 2 and 4)
#define ITEM_ICON           2           // pictogram
#define ITEM_GLYPH6         3           // 6 x 10 character (font 0)

// ---------- Colors (RGB565 and COL_xxx in protocole.h) ----------
#define SWAP16(c)           ((uint16_t)((((c) & 0xFF) << 8) | (((c) >> 8) & 0xFF)))  // ST7789 wants high byte first
#define DEF_FG              COL_WHITE
#define DEF_BG              COL_BLACK

// ---------- Misc ----------
#define BOOT_TEST           1
#define BOOT_ICON           (LNK_ICON_NB - 1)   // pictogram loaded by the start-up test (the Pico may replace it)
#define STATS_PERIOD_US     5000000     // console statistics every 5 s
#define ERR_PRINT_MAX       20          // decoding errors printed in full

#endif  // CONST_H
