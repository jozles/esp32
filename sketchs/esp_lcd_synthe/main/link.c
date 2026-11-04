#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include "driver/spi_slave.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#include "const.h"
#include "link.h"

static spi_slave_transaction_t  trans[LNK_NB_RX_BUF];
static spi_slave_transaction_t* cur;

// Called by the driver (interrupt) when a buffer is armed: the Pico may send.
static void IRAM_ATTR post_setup(spi_slave_transaction_t* t)
{
    WRITE_PERI_REG(GPIO_OUT_W1TS_REG, 1u << LNK_PIN_READY);
}

// Called by the driver (interrupt) when CS goes high at the end of an order.
static void IRAM_ATTR post_trans(spi_slave_transaction_t* t)
{
    WRITE_PERI_REG(GPIO_OUT_W1TC_REG, 1u << LNK_PIN_READY);
}

void link_init(void)
{
    gpio_config_t rdy = { .pin_bit_mask = 1ULL << LNK_PIN_READY, .mode = GPIO_MODE_OUTPUT };
    ESP_ERROR_CHECK(gpio_config(&rdy));
    gpio_set_level(LNK_PIN_READY, 0);

    // defined levels when the Pico is not connected
    gpio_set_pull_mode(LNK_PIN_CS, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(LNK_PIN_SCLK, GPIO_PULLDOWN_ONLY);
    gpio_set_pull_mode(LNK_PIN_MOSI, GPIO_PULLDOWN_ONLY);

    spi_bus_config_t bus = {
        .mosi_io_num = LNK_PIN_MOSI,
        .miso_io_num = -1,                      // the ESP never answers
        .sclk_io_num = LNK_PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_slave_interface_config_t slv = {
        .mode = LNK_SPI_MODE,
        .spics_io_num = LNK_PIN_CS,
        .queue_size = LNK_NB_RX_BUF,
        .flags = 0,
        .post_setup_cb = post_setup,
        .post_trans_cb = post_trans,
    };
    ESP_ERROR_CHECK(spi_slave_initialize(LNK_HOST, &bus, &slv, SPI_DMA_CH_AUTO));

    for (int i = 0; i < LNK_NB_RX_BUF; i++) {
        uint8_t* b = heap_caps_malloc(LNK_RX_BUF_SIZE, MALLOC_CAP_DMA);
        if (b == NULL) abort();
        memset(&trans[i], 0, sizeof trans[i]);
        trans[i].length = LNK_RX_BUF_SIZE * 8;  // in bits
        trans[i].rx_buffer = b;
        trans[i].tx_buffer = NULL;
        ESP_ERROR_CHECK(spi_slave_queue_trans(LNK_HOST, &trans[i], portMAX_DELAY));
    }
}

void link_wait(const uint8_t** buf, int* len)
{
    ESP_ERROR_CHECK(spi_slave_get_trans_result(LNK_HOST, &cur, portMAX_DELAY));
    *buf = cur->rx_buffer;
    *len = cur->trans_len / 8;                  // bits received -> bytes
}

void link_release(void)
{
    ESP_ERROR_CHECK(spi_slave_queue_trans(LNK_HOST, cur, portMAX_DELAY));
}
