#include <stdlib.h>
#include <string.h>
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"

#define RMT_CLK_HZ 10000000
#define T0H 3
#define T0L 9
#define T1H 9
#define T1L 3
#define RESET_TICKS 500
#define RMT_SYMBOL(duration0, level0, duration1, level1) \
    ((uint32_t)(duration0) | ((uint32_t)(level0) << 15) | ((uint32_t)(duration1) << 16) | ((uint32_t)(level1) << 31))

static rmt_channel_handle_t chan = NULL;
static rmt_encoder_handle_t encoder = NULL;

typedef struct {
    rmt_encoder_t base;
    rmt_encoder_t *bytes_encoder;
    rmt_encoder_t *copy_encoder;
    rmt_symbol_word_t reset_code;
    int state;
} ws2812_t;

static size_t encode(rmt_encoder_t *enc, rmt_channel_handle_t ch,
                     const void *data, size_t len, rmt_encode_state_t *ret)
{
    ws2812_t *ws = __containerof(enc, ws2812_t, base);
    size_t out = 0;
    rmt_encode_state_t state = RMT_ENCODING_RESET;

    if (ws->state == 0) {
        out += ws->bytes_encoder->encode(ws->bytes_encoder, ch, data, len, &state);
        if (state & RMT_ENCODING_COMPLETE) ws->state = 1;
        if (state & RMT_ENCODING_MEM_FULL) {
            *ret = RMT_ENCODING_MEM_FULL;
            return out;
        }
    }

    if (ws->state == 1) {
        out += ws->copy_encoder->encode(ws->copy_encoder, ch,
                                        &ws->reset_code, sizeof(ws->reset_code), &state);
        if (state & RMT_ENCODING_COMPLETE) {
            ws->state = 0;
            state = RMT_ENCODING_COMPLETE;
        }
    }

    *ret = state;
    return out;
}

static esp_err_t del(rmt_encoder_t *enc)
{
    ws2812_t *ws = __containerof(enc, ws2812_t, base);
    rmt_del_encoder(ws->bytes_encoder);
    rmt_del_encoder(ws->copy_encoder);
    free(ws);
    return ESP_OK;
}

static esp_err_t reset(rmt_encoder_t *enc)
{
    ws2812_t *ws = __containerof(enc, ws2812_t, base);
    rmt_encoder_reset(ws->bytes_encoder);
    rmt_encoder_reset(ws->copy_encoder);
    ws->state = 0;
    return ESP_OK;
}

static void init_encoder()
{
    ws2812_t *ws = calloc(1, sizeof(ws2812_t));

    ws->base.encode = encode;
    ws->base.del = del;
    ws->base.reset = reset;

    rmt_bytes_encoder_config_t b;
    memset(&b, 0, sizeof(b));
    b.bit0.val = RMT_SYMBOL(T0H, 1, T0L, 0);
    b.bit1.val = RMT_SYMBOL(T1H, 1, T1L, 0);
    b.flags.msb_first = 1;

    rmt_new_bytes_encoder(&b, &ws->bytes_encoder);

    rmt_copy_encoder_config_t c;
    memset(&c, 0, sizeof(c));
    rmt_new_copy_encoder(&c, &ws->copy_encoder);

    ws->reset_code.level0 = 0;
    ws->reset_code.duration0 = RESET_TICKS;

    encoder = &ws->base;
}


void configure_led(void)
{
    rmt_tx_channel_config_t cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = NEOPIXEL_GPIO,
        .resolution_hz = RMT_CLK_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };

    rmt_new_tx_channel(&cfg, &chan);
    init_encoder();
    rmt_enable(chan);
}

void set_led_color(rgb_t c)
{
    uint8_t grb[3] = {c.g, c.r, c.b};

    rmt_transmit_config_t tx = {0};
    rmt_encoder_reset(encoder);
    rmt_transmit(chan, encoder, grb, sizeof(grb), &tx);
    rmt_tx_wait_all_done(chan, pdMS_TO_TICKS(100));
}