#ifndef TFT_H
#define TFT_H

#include <stdint.h>

#define TFT_BLACK      0x0000
#define TFT_WHITE      0xFFFF
#define TFT_RED        0xF800
#define TFT_GREEN      0x07E0
#define TFT_BLUE       0x001F
#define TFT_YELLOW     0xFFE0
#define TFT_CYAN       0x07FF
#define TFT_ORANGE     0xFD20
#define TFT_GRAY       0x8410
#define TFT_NAVY       0x000F

typedef struct {
    uint32_t cs;
    uint32_t dc;
    uint32_t reset;
} tft_t;

extern const tft_t tft1;
extern const tft_t tft2;

void tft_init(const tft_t *tft);

void tft_clear(
    const tft_t *tft,
    uint16_t color
);

void tft_fill_rect(
    const tft_t *tft,
    int x, int y,
    int w, int h,
    uint16_t color
);

void tft_draw_pixel(
    const tft_t *tft,
    int x, int y,
    uint16_t color
);

void tft_draw_line(
    const tft_t *tft,
    int x0, int y0,
    int x1, int y1,
    uint16_t color
);

void tft_draw_text(
    const tft_t *tft,
    int x, int y,
    const char *text,
    uint16_t fg,
    uint16_t bg,
    uint8_t scale
);

void tft_draw_image(
    const tft_t *tft,
    int x, int y,
    int w, int h,
    const uint8_t *pixels
);

#endif