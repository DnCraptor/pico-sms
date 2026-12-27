#include "graphics.h"
#include <string.h>
#include "pico.h"
#include "hardware/sync.h"

volatile uint8_t graphics_border = 0;

const graphics_osd_t* volatile graphics_osd = NULL;

void graphics_set_osd(const char* text, int y) {
    static graphics_osd_t page[2]; // the scanline code may still read the one shown
    static uint8_t next = 0;
    if (!text || !*text) {
        graphics_osd = NULL;
        return;
    }
    graphics_osd_t* const osd = &page[next];
    next ^= 1;
    int cols = 0;
    for (; cols < OSD_COLS && text[cols]; ++cols)
        for (int row = 0; row < 8; ++row)
            osd->bits[row + 1][cols] = font_6x8[(uint8_t)text[cols] * 8 + row]; // the rows 0 and 9 stay empty
    osd->cols = (uint8_t)cols;
    osd->y = (int16_t)(y | 1);
    __dmb();
    graphics_osd = osd;
}

void __noinline __not_in_flash_func(graphics_osd_line)(uint8_t* line, int y) {
    const graphics_osd_t* const osd = graphics_osd;
    if (!osd) return;
    const unsigned row = (unsigned)(y - osd->y);
    if (row >= OSD_ROWS) return;
    const uint8_t* bits = osd->bits[row];
    const int cols = osd->cols;
    volatile uint8_t* out = line + 160 - cols * 3 - OSD_PAD; // volatile: no memset calls
    for (int i = OSD_PAD; i--;) *out++ = OSD_BG;
    for (int c = cols; c--;) {
        unsigned glyph = *bits++;
        for (int i = 6; i--; glyph >>= 1) *out++ = glyph & 1 ? OSD_FG : OSD_BG;
    }
    for (int i = OSD_PAD; i--;) *out++ = OSD_BG;
}

void draw_text(const char string[TEXTMODE_COLS + 1], uint32_t x, uint32_t y, uint8_t color, uint8_t bgcolor) {
    uint8_t* t_buf = text_buffer + TEXTMODE_COLS * 2 * y + 2 * x;
    for (int xi = TEXTMODE_COLS * 2; xi--;) {
        if (!*string) break;
        *t_buf++ = *string++;
        *t_buf++ = bgcolor << 4 | color & 0xF;
    }
}

void draw_window(const char title[TEXTMODE_COLS + 1], uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    char line[width + 1];
    memset(line, 0, sizeof line);
    width--;
    height--;
    // Рисуем рамки

    memset(line, 0xCD, width); // ═══


    line[0] = 0xC9; // ╔
    line[width] = 0xBB; // ╗
    draw_text(line, x, y, 11, 1);

    line[0] = 0xC8; // ╚
    line[width] = 0xBC; //  ╝
    draw_text(line, x, height + y, 11, 1);

    memset(line, ' ', width);
    line[0] = line[width] = 0xBA;

    for (int i = 1; i < height; i++) {
        draw_text(line, x, y + i, 11, 1);
    }

    snprintf(line, width - 1, " %s ", title);
    draw_text(line, x + (width - strlen(line)) / 2, y, 14, 3);
}
