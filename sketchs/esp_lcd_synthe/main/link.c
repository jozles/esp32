#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include "driver/uart.h"
#include "const.h"
#include "packet.h"
#include "link.h"

static pkt_parser_t parser;
static uint8_t      chunk[256];                 // bytes read from the driver, not yet parsed
static int          chunk_len, chunk_pos;
static uint32_t     nb_err;

void link_init(void)
{
    uart_config_t cfg = {
        .baud_rate = LNK_UART_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_RTS,      // RTS raised when the reception memory is full
        .rx_flow_ctrl_thresh = LNK_RTS_THRESH,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(LNK_UART_NUM, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(LNK_UART_NUM, UART_PIN_NO_CHANGE, LNK_PIN_RX, LNK_PIN_RTS, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(LNK_UART_NUM, LNK_UART_RXBUF, 0, 0, NULL, 0));
    pkt_init(&parser);
}

void link_wait(const uint8_t** buf, int* len)
{
    for (;;) {
        if (chunk_pos >= chunk_len) {
            // wait for one byte, then take whatever else is already there
            int n = uart_read_bytes(LNK_UART_NUM, chunk, 1, pdMS_TO_TICKS(LNK_GAP_MS));
            if (n <= 0) {
                if (parser.state != PKT_ST_SYNC) {      // silence inside a packet: drop it
                    pkt_init(&parser);
                    nb_err++;
                }
                continue;
            }
            size_t avail = 0;
            uart_get_buffered_data_len(LNK_UART_NUM, &avail);
            if (avail > sizeof chunk - 1) avail = sizeof chunk - 1;
            if (avail) n += uart_read_bytes(LNK_UART_NUM, chunk + 1, avail, 0);
            chunk_len = n;
            chunk_pos = 0;
        }
        int r = pkt_feed(&parser, chunk[chunk_pos++]);
        if (r > 0) {                            // parser.buf stays valid until the next call
            *buf = parser.buf;
            *len = r;
            return;
        }
        if (r < 0) nb_err++;
    }
}

uint32_t link_errors(void) { return nb_err; }
