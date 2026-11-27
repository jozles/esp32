#ifndef CONST_H
#define CONST_H

#define VERSION "1.1"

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

// ---------- Link from the Pico: UART2, RX on IO35 (P3), "ready" (RTS) on IO22 (P3/CN1) ----------
#define LNK_UART_NUM        UART_NUM_2
#define LNK_PIN_RX          35          // from the Pico TX (GP16)
#define LNK_PIN_RTS         22          // to the Pico CTS (GP18): low = ready to receive
#define LNK_UART_BAUD       4000000     // 2000000 if errors appear (same value on the Pico)
#define LNK_UART_RXBUF      8192        // driver reception memory (bytes)
#define LNK_RTS_THRESH      100         // hardware FIFO level that raises RTS (max 127)
#define LNK_GAP_MS          20          // silence inside a packet: packet dropped, resync

// Same values as in the Pico const.h
// packet: LNK_SYNC, length of the orders (2 bytes, low first), orders, sum of the order bytes (8 bits)
#define LNK_SYNC            0xA5
#define LNK_PKT_MAX         2048        // largest orders part of a packet (bytes)
#define LNK_CMD_TEXT        'T'
#define LNK_CMD_FONT        'P'
#define LNK_CMD_POS         'A'
#define LNK_CMD_CLEAR       'C'
#define LNK_CMD_COLOR       'K'
#define LNK_CMD_GRAPH       'G'
#define LNK_CMD_ZONE        'Z'         // scrolling zone: y (2 bytes), lines (1), pitch in pixels (1)
#define LNK_CMD_UP          'U'         // scroll up, new line (UTF-8 text) written at the bottom
#define LNK_CMD_DOWN        'D'         // scroll down, new line written at the top
#define LNK_FONT_MAX        4           // P: size multiplier 1..4 (16, 32, 48, 64 px high)
#define LNK_HDR_SIZE        3
#define LNK_TEXT_MAX        160
#define LNK_GRAPH_MAX_PIX   320
#define LNK_GRAPH_PIX_SIZE  6
#define LNK_SCROLL_MAX_LINES 15         // 240 / 16
#define LNK_CMD_BITMAP      'B'         // load a pictogram: number, width, height (1 byte each), then the pixels
                                        // (1 bit per pixel, leftmost pixel in bit 7, each row starts on a new byte)
#define LNK_CMD_ICON_AT     'J'         // draw a pictogram: number (1 byte), x, y (top-left corner); text position unchanged
#define LNK_ICON_BOTTOM     0x01        // in a text, followed by 0x80 + number: pictogram, bottom on the baseline
#define LNK_ICON_TOP        0x02        // same, top on the top of the character cell
#define LNK_ICON_MIDDLE     0x03        // same, centred on the cell height (odd remainder at the bottom)
#define LNK_ICON_FLAG       0x80        // high bit of the byte that follows LNK_ICON_xxx
#define LNK_ICON_NB         128         // pictograms 0..127
#define LNK_ICON_MAX_BYTES  512         // pixel bytes of one pictogram
#define ICON_POOL_BYTES     32768       // memory for all the pictograms

// Packet parser states and results
#define PKT_ST_SYNC         0
#define PKT_ST_LEN_LO       1
#define PKT_ST_LEN_HI       2
#define PKT_ST_DATA         3
#define PKT_ST_SUM          4
#define PKT_NONE            0           // more bytes needed
#define PKT_ERR_LEN         (-1)        // length 0 or too large
#define PKT_ERR_SUM         (-2)        // wrong sum

// Decoder return codes
#define DEC_OK              0
#define DEC_ERR_SHORT       (-1)        // fewer than 3 bytes received
#define DEC_ERR_TRUNC       (-2)        // n larger than the received data
#define DEC_ERR_LEN         (-3)        // n does not match the command
#define DEC_ERR_VALUE       (-4)        // invalid parameter (font number, zone...)
#define DEC_ERR_UNKNOWN     (-5)        // unknown command letter, order skipped

// ---------- Font (fixed width) ----------
#define CHAR_W              8           // character cell width at size 1 (pixels)
#define CHAR_H              16          // character cell height at size 1 (pixels)
#define CHAR_BASE           13          // baseline: first row under the letters (8 x 16 font)
#define CHAR32_W            16          // 16 x 32 font, used for sizes 2 (as is) and 4 (doubled)
#define CHAR32_H            32
#define CHAR32_BASE         26          // baseline of the 16 x 32 font
#define FONT_FIRST          32
#define FONT_LAST           126
#define FONT_REPLACE        '?'         // shown for characters not in the font

// ---------- Drawing buffer: full width, largest font height ----------
#define LINE_BUF_PIX        (SCREEN_W * CHAR_H * LNK_FONT_MAX)
#define ICON_BUF_PIX        (LNK_ICON_MAX_BYTES * 8)    // parts of a pictogram outside the text line

// ---------- Kinds of items in a text line ----------
#define ITEM_GLYPH16        0           // 8 x 16 character (sizes 1 and 3)
#define ITEM_GLYPH32        1           // 16 x 32 character (sizes 2 and 4)
#define ITEM_ICON           2           // pictogram

// ---------- Colours, as displayed by this panel (BGR order: blue in the high bits, red in the low bits) ----------
#define RGB565(r, g, b)     ((uint16_t)((((b) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((r) >> 3)))
#define SWAP16(c)           ((uint16_t)((((c) & 0xFF) << 8) | (((c) >> 8) & 0xFF)))  // ST7789 wants high byte first
#define COL_BLACK           0x0000
#define COL_WHITE           0xFFFF
#define COL_RED             0x001F
#define COL_GREEN           0x07E0
#define COL_BLUE            0xF800
#define COL_YELLOW          0x07FF
#define COL_CYAN            0xFFE0
#define COL_MAGENTA         0xF81F
#define COL_GREY            0x7BEF
#define COL_ORANGE          0x05BF
#define DEF_FG              COL_WHITE
#define DEF_BG              COL_BLACK

// ---------- Misc ----------
#define BOOT_TEST           1
#define STATS_PERIOD_US     5000000     // console statistics every 5 s
#define ERR_PRINT_MAX       20          // decoding errors printed in full

#endif  // CONST_H