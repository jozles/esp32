#ifndef CONST_H
#define CONST_H

// ---------- Screen (landscape) ----------
#define SCREEN_W            320
#define SCREEN_H            240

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

// ---------- SPI link from the Pico (slave on SPI3, connector P3) ----------
#define LNK_HOST            SPI3_HOST
#define LNK_PIN_SCLK        18
#define LNK_PIN_MOSI        23
#define LNK_PIN_CS          27
#define LNK_PIN_READY       22          // handshake on P4: high = ready to receive
#define LNK_SPI_MODE        0
#define LNK_NB_RX_BUF       4

// Same values as in the Pico const.h
#define LNK_CMD_TEXT        'T'
#define LNK_CMD_FONT        'P'
#define LNK_CMD_POS         'A'
#define LNK_CMD_CLEAR       'C'
#define LNK_CMD_COLOR       'K'
#define LNK_CMD_GRAPH       'G'
#define LNK_FONT_MAX        4           // P: size multiplier 1..4 (16, 32, 48, 64 px high)
#define LNK_HDR_SIZE        3
#define LNK_TEXT_MAX        160
#define LNK_GRAPH_MAX_PIX   320
#define LNK_GRAPH_PIX_SIZE  6
#define LNK_PAD4(n)         (((n) + 3u) & ~3u)
#define LNK_GRAPH_BUF_SIZE  LNK_PAD4(LNK_HDR_SIZE + LNK_GRAPH_MAX_PIX * LNK_GRAPH_PIX_SIZE)
#define LNK_RX_BUF_SIZE     LNK_GRAPH_BUF_SIZE  // largest order: 1924 bytes

// Decoder return codes
#define DEC_OK              0
#define DEC_ERR_SHORT       (-1)        // fewer than 3 bytes received
#define DEC_ERR_TRUNC       (-2)        // n larger than the received data
#define DEC_ERR_LEN         (-3)        // n does not match the command
#define DEC_ERR_VALUE       (-4)        // invalid parameter (font number...)
#define DEC_ERR_UNKNOWN     (-5)        // unknown command letter, order skipped

// ---------- Font ----------
#define FONT_H              16
#define FONT_FIRST          32
#define FONT_LAST           126
#define FONT_REPLACE        '?'         // shown for characters not in the font

// ---------- Drawing buffer: full width, largest font height ----------
#define LINE_BUF_PIX        (SCREEN_W * FONT_H * LNK_FONT_MAX)

// ---------- RGB565 colours ----------
#define RGB565(r, g, b)     ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define SWAP16(c)           ((uint16_t)((((c) & 0xFF) << 8) | (((c) >> 8) & 0xFF)))  // ST7789 wants high byte first
#define COL_BLACK           0x0000
#define COL_WHITE           0xFFFF
#define COL_RED             0xF800
#define COL_GREEN           0x07E0
#define COL_BLUE            0x001F
#define COL_YELLOW          0xFFE0
#define COL_CYAN            0x07FF
#define COL_MAGENTA         0xF81F
#define COL_GREY            0x7BEF
#define COL_ORANGE          0xFDA0
#define DEF_FG              COL_WHITE
#define DEF_BG              COL_BLACK

// ---------- Misc ----------
#define BOOT_TEST           1           // 1: draw the character set at power-up
#define STATS_PERIOD_US     5000000     // console statistics every 5 s
#define ERR_PRINT_MAX       20          // decoding errors printed in full

#endif
