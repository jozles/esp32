#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "const.h"
#include "lcd.h"
#include "render.h"
#include "decoder.h"
#include "link.h"
#include "boot_screen.h"

void app_main(void)
{
    lcd_init();
    render_init();
    decoder_init();
#if BOOT_TEST
    boot_screen();
    lcd_wait_idle();                    // the last transfer must end before the SPI slave setup
#endif
    link_init();
    printf("lcd_link ready: UART %d bit/s, RX IO%d, RTS IO%d, LCD %d MHz\n",
           LNK_UART_BAUD, LNK_PIN_RX, LNK_PIN_RTS, LCD_SPI_FREQ / 1000000);

    uint32_t nb_orders = 0, nb_err = 0, nb_printed = 0;
    int64_t  t_max = 0, next = esp_timer_get_time() + STATS_PERIOD_US;

    for (;;) {
        const uint8_t* buf;
        int len;
        link_wait(&buf, &len);
        int64_t t0 = esp_timer_get_time();
        int nb;
        int r = decoder_process_packet(buf, len, &nb);
        int64_t dt = esp_timer_get_time() - t0;
        uint8_t cmd = len > 0 ? buf[0] : 0;
        int n = len >= LNK_HDR_SIZE ? (buf[1] | (buf[2] << 8)) : -1;

        nb_orders += nb;
        if (dt > t_max) t_max = dt;
        if (r != DEC_OK) {
            nb_err++;
            if (nb_printed < ERR_PRINT_MAX) {
                printf("error %d: cmd=0x%02X n=%d received=%d\n", r, cmd, n, len);
                nb_printed++;
            }
        }
        if (esp_timer_get_time() >= next) {     // printed only when orders arrive
            printf("orders=%" PRIu32 " order errors=%" PRIu32 " link errors=%" PRIu32 " max_time=%" PRId64 " us\n",
                   nb_orders, nb_err, link_errors(), t_max);
            t_max = 0;
            next = esp_timer_get_time() + STATS_PERIOD_US;
        }
    }
}
