/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <math.h>

#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/gpio.h"
#include "hardware/clocks.h"

#include "graphics.h"

#include <string.h>
#include <pico/multicore.h>

#include "st7789.pio.h"
#include "hardware/dma.h"

#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 320
#endif

#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 240
#endif

// Preserve the original 252 MHz / 3 / 2 = 42 MHz serial clock.
#define SERIAL_CLK_DIV (clock_get_hz(clk_sys) / 84000000.0f)
#define MADCTL_BGR_PIXEL_ORDER (1<<3)
#define MADCTL_ROW_COLUMN_EXCHANGE (1<<5)
#define MADCTL_COLUMN_ADDRESS_ORDER_SWAP (1<<6)


#define CHECK_BIT(var, pos) (((var)>>(pos)) & 1)

static uint sm = 0;
static PIO pio = pio0;
static uint st7789_chan;

uint16_t __scratch_y("tft_palette") palette[256];

uint8_t* text_buffer = NULL;
static uint8_t* graphics_buffer = NULL;

static uint graphics_buffer_width = 0;
static uint graphics_buffer_height = 0;
static int graphics_buffer_shift_x = 0;
static int graphics_buffer_shift_y = 0;

enum graphics_mode_t graphics_mode = GRAPHICSMODE_DEFAULT;

static const uint8_t init_seq[] = {
    1, 20, 0x01, // Software reset
    1, 10, 0x11, // Exit sleep mode
    2, 2, 0x3a, 0x55, // Set colour mode to 16 bit
#ifdef ILI9341
    // ILI9341
    2, 0, 0x36, MADCTL_ROW_COLUMN_EXCHANGE | MADCTL_BGR_PIXEL_ORDER, // Set MADCTL
#else
    // ST7789
    2, 0, 0x36, MADCTL_COLUMN_ADDRESS_ORDER_SWAP | MADCTL_ROW_COLUMN_EXCHANGE, // Set MADCTL
#endif

    5, 0, 0x2a, 0x00, 0x00, SCREEN_WIDTH >> 8, SCREEN_WIDTH & 0xff, // CASET: column addresses
    5, 0, 0x2b, 0x00, 0x00, SCREEN_HEIGHT >> 8, SCREEN_HEIGHT & 0xff, // RASET: row addresses
    1, 2, 0x20, // Inversion OFF
    1, 2, 0x13, // Normal display on, then 10 ms delay
    1, 2, 0x29, // Main screen turn on, then wait 500 ms
    0 // Terminate list
};
// Format: cmd length (including cmd byte), post delay in units of 5 ms, then cmd payload
// Note the delays have been shortened a little

static inline void lcd_set_dc_cs(const bool dc, const bool cs) {
    sleep_us(5);
    gpio_put_masked((1u << TFT_DC_PIN) | (1u << TFT_CS_PIN), !!dc << TFT_DC_PIN | !!cs << TFT_CS_PIN);
    sleep_us(5);
}

static inline void lcd_write_cmd(const uint8_t* cmd, size_t count) {
    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(0, 0);
    st7789_lcd_put(pio, sm, *cmd++);
    if (count >= 2) {
        st7789_lcd_wait_idle(pio, sm);
        lcd_set_dc_cs(1, 0);
        for (size_t i = 0; i < count - 1; ++i)
            st7789_lcd_put(pio, sm, *cmd++);
    }
    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(1, 1);
}

static inline void lcd_set_window(const uint16_t x,
                                  const uint16_t y,
                                  const uint16_t width,
                                  const uint16_t height) {
    static uint8_t screen_width_cmd[] = { 0x2a, 0x00, 0x00, SCREEN_WIDTH >> 8, SCREEN_WIDTH & 0xff };
    static uint8_t screen_height_command[] = { 0x2b, 0x00, 0x00, SCREEN_HEIGHT >> 8, SCREEN_HEIGHT & 0xff };
    screen_width_cmd[2] = x;
    screen_width_cmd[4] = x + width - 1;

    screen_height_command[2] = y;
    screen_height_command[4] = y + height - 1;
    lcd_write_cmd(screen_width_cmd, 5);
    lcd_write_cmd(screen_height_command, 5);
}

static inline void lcd_init(const uint8_t* init_seq) {
    const uint8_t* cmd = init_seq;
    while (*cmd) {
        lcd_write_cmd(cmd + 2, *cmd);
        sleep_ms(*(cmd + 1) * 5);
        cmd += *cmd + 2;
    }
}

static inline void start_pixels() {
    const uint8_t cmd = 0x2c; // RAMWR
    st7789_lcd_wait_idle(pio, sm);
    st7789_set_pixel_mode(pio, sm, false);
    lcd_write_cmd(&cmd, 1);
    st7789_set_pixel_mode(pio, sm, true);
    lcd_set_dc_cs(1, 0);
}

void stop_pixels() {
    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(1, 1);
    st7789_set_pixel_mode(pio, sm, false);
}

void create_dma_channel() {
    st7789_chan = dma_claim_unused_channel(true);

    dma_channel_config c = dma_channel_get_default_config(st7789_chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);

    dma_channel_configure(
        st7789_chan, // Channel to be configured
        &c, // The configuration we just created
        &pio->txf[sm], // The write address
        NULL, // The initial read address - set later
        0, // Number of transfers - set later
        false // Don't start yet
    );
}

void graphics_init() {
    const uint offset = pio_add_program(pio, &st7789_lcd_program);
    sm = pio_claim_unused_sm(pio, true);
    st7789_lcd_program_init(pio, sm, offset, TFT_DATA_PIN, TFT_CLK_PIN, SERIAL_CLK_DIV);

    gpio_init(TFT_CS_PIN);
    gpio_init(TFT_DC_PIN);
    gpio_init(TFT_RST_PIN);
    gpio_init(TFT_LED_PIN);
    gpio_set_dir(TFT_CS_PIN, GPIO_OUT);
    gpio_set_dir(TFT_DC_PIN, GPIO_OUT);
    gpio_set_dir(TFT_RST_PIN, GPIO_OUT);
    gpio_set_dir(TFT_LED_PIN, GPIO_OUT);

    gpio_put(TFT_CS_PIN, 1);
    gpio_put(TFT_RST_PIN, 1);
    lcd_init(init_seq);
    gpio_put(TFT_LED_PIN, 1);

    for (int i = 0; i < (int)(sizeof palette / sizeof palette[0]); i++) { // 256 entries, not 512 bytes
        graphics_set_palette(i, 0x0000);
    }
    clrScr(0);

    create_dma_channel();
}

inline void graphics_set_mode(const enum graphics_mode_t mode) {
    graphics_mode = -1;
    sleep_ms(16);
    clrScr(0);
    graphics_mode = mode;
}

void graphics_reclock(void) {
    pio_sm_set_clkdiv(pio, sm, SERIAL_CLK_DIV);
    pio_sm_clkdiv_restart(pio, sm);
}

void graphics_set_buffer(uint8_t* buffer, const uint16_t width, const uint16_t height) {
    graphics_buffer = buffer;
    graphics_buffer_width = width;
    graphics_buffer_height = height;
}

void graphics_set_textbuffer(uint8_t* buffer) {
    text_buffer = buffer;
}

void graphics_set_offset(const int x, const int y) {
    graphics_buffer_shift_x = x;
    graphics_buffer_shift_y = y;
}

void clrScr(const uint8_t color) {
    memset(&graphics_buffer[0], 0, graphics_buffer_height * graphics_buffer_width);
    lcd_set_window(0, 0,SCREEN_WIDTH,SCREEN_HEIGHT);
    uint32_t i = SCREEN_WIDTH * SCREEN_HEIGHT;
    start_pixels();
    while (--i) {
        st7789_lcd_put_pixel(pio, sm, 0x0000);
    }
    stop_pixels();
}

void st7789_dma_pixels(const uint16_t* pixels, const uint num_pixels) {
    // Ensure any previous transfer is finished.
    dma_channel_wait_for_finish_blocking(st7789_chan);

    dma_channel_hw_addr(st7789_chan)->read_addr = (uintptr_t)pixels;
    dma_channel_hw_addr(st7789_chan)->transfer_count = num_pixels;
    const uint ctrl = dma_channel_hw_addr(st7789_chan)->ctrl_trig;
    dma_channel_hw_addr(st7789_chan)->ctrl_trig = ctrl | DMA_CH0_CTRL_TRIG_INCR_READ_BITS;
}

/* One line of the picture: pad, width pixels of the SMS bitmap row (x2
   when twice), pad, all in RGB565 through the palette */
static inline __attribute__((always_inline)) void lcd_put_row(const uint8_t* src, const int pad,
                                                              const int width, const bool twice,
                                                              const uint16_t c0) {
    for (int i = pad; i > 0; --i) st7789_lcd_put_pixel(pio, sm, c0);
    for (int x = 0; x < width; ++x) {
        const uint16_t c = palette[src[x] & 0x1F];
        st7789_lcd_put_pixel(pio, sm, c);
        if (twice) st7789_lcd_put_pixel(pio, sm, c);
    }
    for (int i = SCREEN_WIDTH - pad - width * (twice ? 2 : 1); i > 0; --i) st7789_lcd_put_pixel(pio, sm, c0);
}

static inline __attribute__((always_inline)) void lcd_put_blank(const uint16_t c0) {
    for (int i = SCREEN_WIDTH; i > 0; --i) st7789_lcd_put_pixel(pio, sm, c0);
}

/* The rows of the OSD box (outside of the picture): the border and the box */
static bool __noinline __not_in_flash_func(lcd_put_osd)(const int y, const uint16_t c0) {
    const graphics_osd_t* const osd = graphics_osd;
    if (!osd) return false;
    const unsigned row = (unsigned)(y - osd->y);
    if (row >= OSD_ROWS) return false;
    const uint8_t* const bits = osd->bits[row];
    const int cols = osd->cols;
    const int pad = SCREEN_WIDTH / 2 - cols * 3 - OSD_PAD;
    for (int i = pad; i > 0; --i) st7789_lcd_put_pixel(pio, sm, c0);
    for (int i = OSD_PAD; i > 0; --i) st7789_lcd_put_pixel(pio, sm, 0x0000);
    for (int c = 0; c < cols; ++c) {
        unsigned glyph = bits[c];
        for (int i = 6; i > 0; --i, glyph >>= 1) st7789_lcd_put_pixel(pio, sm, glyph & 1 ? 0xFFFF : 0x0000);
    }
    for (int i = OSD_PAD; i > 0; --i) st7789_lcd_put_pixel(pio, sm, 0x0000);
    for (int i = pad; i > 0; --i) st7789_lcd_put_pixel(pio, sm, c0);
    return true;
}

// main RAM, not SCRATCH_Y (the RP2040 core0 stack lives there)
__inline void __not_in_flash("refresh_lcd") refresh_lcd() {
    switch (graphics_mode) {
        case TEXTMODE_DEFAULT:
            lcd_set_window(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
            start_pixels();
            for (int y = 0; y < SCREEN_HEIGHT; y++) {
                // TODO add auto adjustable padding?
                st7789_lcd_put_pixel(pio, sm, 0x0000);

                for (int x = 0; x < TEXTMODE_COLS; x++) {
                    const uint16_t offset = (y / 8) * (TEXTMODE_COLS * 2) + x * 2;
                    const uint8_t c = text_buffer[offset];
                    const uint8_t colorIndex = text_buffer[offset + 1];
                    const uint8_t glyph_row = font_6x8[c * 8 + y % 8];

                    for (uint8_t bit = 0; bit < 6; bit++) {
                        st7789_lcd_put_pixel(pio, sm, textmode_palette[(c && CHECK_BIT(glyph_row, bit))
                                                                       ? colorIndex & 0x0F
                                                                       : colorIndex >> 4 & 0x0F]);
                    }
                }
                st7789_lcd_put_pixel(pio, sm, 0x0000);
            }
            stop_pixels();
            break;
        case GRAPHICSMODE_DEFAULT: {
            /* the SMS bitmap, 256x192 or 256x224 (the per-line loops of the
               padding never ended and moved y: a hang) */
            lcd_set_window(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
            start_pixels();
            const uint16_t c0 = palette[graphics_border];
            const int rows = (int)graphics_buffer_height;
            for (int y = 0; y < SCREEN_HEIGHT; ++y) {
                if (lcd_put_osd(y, c0)) continue;
                const int row = y - PICTURE_TOP(rows);
                if (row < 0 || row >= rows) lcd_put_blank(c0);
                else lcd_put_row(graphics_buffer + row * graphics_buffer_width,
                                 (SCREEN_WIDTH - 256) / 2, 256, false, c0);
            }
            stop_pixels();
            break;
        }
        case GG_160x144: {
            /* the Game Gear window (rows 24..167, columns 48..207 of the
               SMS bitmap) 1:1, centred */
            lcd_set_window(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
            start_pixels();
            const uint16_t c0 = palette[graphics_border];
            for (int y = 0; y < SCREEN_HEIGHT; ++y) {
                if (lcd_put_osd(y, c0)) continue;
                const int row = y - (SCREEN_HEIGHT - 144) / 2;
                if (row < 0 || row >= 144) lcd_put_blank(c0);
                else lcd_put_row(graphics_buffer + (24 + row) * graphics_buffer_width + 48,
                                 (SCREEN_WIDTH - 160) / 2, 160, false, c0);
            }
            stop_pixels();
            break;
        }
        case GG_160x144x4x3: {
            /* the Game Gear window x2 across, x1.5 down: 320x216, centred */
            lcd_set_window(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
            start_pixels();
            const uint16_t c0 = palette[graphics_border];
            for (int y = 0; y < SCREEN_HEIGHT; ++y) {
                if (lcd_put_osd(y, c0)) continue;
                const int line = y - (SCREEN_HEIGHT - 216) / 2;
                if (line < 0 || line >= 216) {
                    lcd_put_blank(c0);
                    continue;
                }
                const int row = (line * 171) >> 8; // line * 2 / 3 for line < 240
                lcd_put_row(graphics_buffer + (24 + row) * graphics_buffer_width + 48,
                            (SCREEN_WIDTH - 320) / 2, 160, true, c0);
            }
            stop_pixels();
            break;
        }
        default:
            break;
    }

    // st7789_lcd_wait_idle(pio, sm);
}


void graphics_set_palette(const uint8_t i, const uint32_t color) {
    palette[i] = (uint16_t)color;
}

