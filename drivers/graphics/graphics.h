#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "stdio.h"
#include "stdint.h"

#ifdef TFT
#include "st7789.h"
#endif
#ifdef HDMI
#include "hdmi.h"
#endif
#ifdef VGA
#include "vga.h"
#endif
#ifdef TV
#include "tv.h"
#endif
#ifdef SOFTTV
#include "tv-software.h"
#endif


#include "font6x8.h"
#include "font8x8.h"
#include "font8x16.h"

enum graphics_mode_t {
    TEXTMODE_DEFAULT,
    GRAPHICSMODE_DEFAULT,

    TEXTMODE_53x30,

    TEXTMODE_160x100,

    CGA_160x200x16,
    CGA_320x200x4,
    CGA_640x200x2,

    TGA_320x200x16,
    EGA_320x200x16x4,
    VGA_320x240x256,
    GG_160x144,
    GG_160x144x4x3,
    // planar VGA
};

// Буффер текстового режима
extern uint8_t* text_buffer;

void graphics_init();
// Reconfigure existing resources after clk_sys changes (renderer quiesced).
void graphics_reclock(void);

void graphics_set_mode(enum graphics_mode_t mode);

void graphics_set_buffer(uint8_t* buffer, uint16_t width, uint16_t height);

void graphics_set_offset(int x, int y);
/* The first row of the Master System's picture on the 240 rows of the screen:
 * 192 rows in the middle; 224 rows a little higher, the OSD fits below them */
#define PICTURE_TOP(rows) ((rows) > 192 ? 4 : 24)

void graphics_set_palette(uint8_t i, uint32_t color);

/* HDMI / VGA / TV-SOFT on RP2350: the picture around the Game Gear window
 * (GG_160x144; the 4:3 "GG 2x" has no room for it), the 2x part of a
 * pico-gameboy GBBP file.  backplane_cells: BACKPLANE_W x 240 cells of 2x2
 * pixels of the 640x480 screen (a TV field line is a cell row), video palette
 * slots 192..199 and 216..239.  The window: cells (BACKPLANE_W - 160) / 2,
 * 48, 160 x 144.  TV-SOFT: 384 cells across (a PAL field line is wider than
 * 4:3 of its 240 lines). */
#if SOFTTV
#define BACKPLANE_W 384
#else
#define BACKPLANE_W 320
#endif
#define BACKPLANE_H 240
#define BACKPLANE_WINDOW_Y 48
extern uint8_t* volatile backplane_cells;
enum backplane_skin_t {
    BACKPLANE_GG_BLACK,
    BACKPLANE_CUSTOM,
};
void graphics_set_backplane(bool on, enum backplane_skin_t skin);
/* a loaded one: fill backplane_buffer() with colour numbers 0..31, then show it */
#define BACKPLANE_LOADED_COLORS 32
uint8_t* backplane_buffer(void);
void backplane_show_loaded(const uint8_t rgb[BACKPLANE_LOADED_COLORS * 3]);

void graphics_set_textbuffer(uint8_t* buffer);

void graphics_set_bgcolor(uint32_t color888);

/* The palette index around the picture, read by the scanline code. */
extern volatile uint8_t graphics_border;

/* One line of text (Demo, REC) in a black box, drawn by the scanline code
 * over its line of the 320 x 240 screen in the game modes: below the game's
 * picture, never in its buffer.  The glyph rows are prepared in RAM by
 * graphics_set_osd() (core 0), the scanline code only reads them. */
#define OSD_COLS 40
#define OSD_ROWS 10    // the text and a row of the box above and below it
#define OSD_PAD 2      // pixels of the box at the left and at the right
typedef struct {
    int16_t y;         // the first row of the box, odd (vga.c: the line buffers alternate)
    uint8_t cols;
    uint8_t bits[OSD_ROWS][OSD_COLS]; // bit 0: the left pixel of 6
} graphics_osd_t;
extern const graphics_osd_t* volatile graphics_osd; // NULL: none
#define OSD_FG 215     // white and black of the text mode palette
#define OSD_BG 200
/* text NULL or "": none; y: the first row of the box */
void graphics_set_osd(const char* text, int y);
/* HDMI, TV: the box over a line of 320 palette indices, y: 0..239 */
void graphics_osd_line(uint8_t* line, int y);

void graphics_set_flashmode(bool flash_line, bool flash_frame);

void draw_text(const char string[TEXTMODE_COLS + 1], uint32_t x, uint32_t y, uint8_t color, uint8_t bgcolor);
void draw_window(const char title[TEXTMODE_COLS + 1], uint32_t x, uint32_t y, uint32_t width, uint32_t height);

void clrScr(uint8_t color);

#ifdef __cplusplus
}
#endif
