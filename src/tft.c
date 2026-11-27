#include "tft.h"
#include "config.h"

#include <stdbool.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/spi.h"

const tft_t tft1 = {
    .cs = TFT_CS_PIN,
    .dc = TFT_DC_PIN,
    .reset = TFT_RESET_PIN
};

const tft_t tft2 = {
    .cs = TFT2_CS_PIN,
    .dc = TFT2_DC_PIN,
    .reset = TFT2_RESET_PIN
};

static bool spi_ready = false;

static const uint8_t font[95][5] = {
    [' ' - 32] = {0x00,0x00,0x00,0x00,0x00},
    ['!' - 32] = {0x00,0x00,0x5F,0x00,0x00},
    ['"' - 32] = {0x00,0x07,0x00,0x07,0x00},
    ['#' - 32] = {0x14,0x7F,0x14,0x7F,0x14},
    ['$' - 32] = {0x24,0x2A,0x7F,0x2A,0x12},
    ['%' - 32] = {0x23,0x13,0x08,0x64,0x62},
    ['&' - 32] = {0x36,0x49,0x55,0x22,0x50},
    ['(' - 32] = {0x00,0x1C,0x22,0x41,0x00},
    [')' - 32] = {0x00,0x41,0x22,0x1C,0x00},
    ['*' - 32] = {0x14,0x08,0x3E,0x08,0x14},
    ['+' - 32] = {0x08,0x08,0x3E,0x08,0x08},
    [',' - 32] = {0x00,0x50,0x30,0x00,0x00},
    ['-' - 32] = {0x08,0x08,0x08,0x08,0x08},
    ['.' - 32] = {0x00,0x60,0x60,0x00,0x00},
    ['/' - 32] = {0x20,0x10,0x08,0x04,0x02},

    ['0' - 32] = {0x3E,0x51,0x49,0x45,0x3E},
    ['1' - 32] = {0x00,0x42,0x7F,0x40,0x00},
    ['2' - 32] = {0x42,0x61,0x51,0x49,0x46},
    ['3' - 32] = {0x21,0x41,0x45,0x4B,0x31},
    ['4' - 32] = {0x18,0x14,0x12,0x7F,0x10},
    ['5' - 32] = {0x27,0x45,0x45,0x45,0x39},
    ['6' - 32] = {0x3C,0x4A,0x49,0x49,0x30},
    ['7' - 32] = {0x01,0x71,0x09,0x05,0x03},
    ['8' - 32] = {0x36,0x49,0x49,0x49,0x36},
    ['9' - 32] = {0x06,0x49,0x49,0x29,0x1E},

    [':' - 32] = {0x00,0x36,0x36,0x00,0x00},
    [';' - 32] = {0x00,0x56,0x36,0x00,0x00},
    ['<' - 32] = {0x08,0x14,0x22,0x41,0x00},
    ['=' - 32] = {0x14,0x14,0x14,0x14,0x14},
    ['>' - 32] = {0x00,0x41,0x22,0x14,0x08},
    ['?' - 32] = {0x02,0x01,0x51,0x09,0x06},
    ['@' - 32] = {0x32,0x49,0x79,0x41,0x3E},

    ['A' - 32] = {0x7E,0x11,0x11,0x11,0x7E},
    ['B' - 32] = {0x7F,0x49,0x49,0x49,0x36},
    ['C' - 32] = {0x3E,0x41,0x41,0x41,0x22},
    ['D' - 32] = {0x7F,0x41,0x41,0x22,0x1C},
    ['E' - 32] = {0x7F,0x49,0x49,0x49,0x41},
    ['F' - 32] = {0x7F,0x09,0x09,0x09,0x01},
    ['G' - 32] = {0x3E,0x41,0x49,0x49,0x7A},
    ['H' - 32] = {0x7F,0x08,0x08,0x08,0x7F},
    ['I' - 32] = {0x00,0x41,0x7F,0x41,0x00},
    ['J' - 32] = {0x20,0x40,0x41,0x3F,0x01},
    ['K' - 32] = {0x7F,0x08,0x14,0x22,0x41},
    ['L' - 32] = {0x7F,0x40,0x40,0x40,0x40},
    ['M' - 32] = {0x7F,0x02,0x0C,0x02,0x7F},
    ['N' - 32] = {0x7F,0x04,0x08,0x10,0x7F},
    ['O' - 32] = {0x3E,0x41,0x41,0x41,0x3E},
    ['P' - 32] = {0x7F,0x09,0x09,0x09,0x06},
    ['Q' - 32] = {0x3E,0x41,0x51,0x21,0x5E},
    ['R' - 32] = {0x7F,0x09,0x19,0x29,0x46},
    ['S' - 32] = {0x46,0x49,0x49,0x49,0x31},
    ['T' - 32] = {0x01,0x01,0x7F,0x01,0x01},
    ['U' - 32] = {0x3F,0x40,0x40,0x40,0x3F},
    ['V' - 32] = {0x1F,0x20,0x40,0x20,0x1F},
    ['W' - 32] = {0x3F,0x40,0x38,0x40,0x3F},
    ['X' - 32] = {0x63,0x14,0x08,0x14,0x63},
    ['Y' - 32] = {0x07,0x08,0x70,0x08,0x07},
    ['Z' - 32] = {0x61,0x51,0x49,0x45,0x43},

    ['[' - 32] = {0x00,0x7F,0x41,0x41,0x00},
    [']' - 32] = {0x00,0x41,0x41,0x7F,0x00},
    ['_' - 32] = {0x40,0x40,0x40,0x40,0x40}
};

static void output_init(
    uint32_t pin,
    bool value
)
{
    gpio_init(pin);
    gpio_put(pin, value);
    gpio_set_dir(pin, GPIO_OUT);
}

static void spi_setup(void)
{
    if (spi_ready) {
        return;
    }

    output_init(TFT_CS_PIN, 1);
    output_init(TFT2_CS_PIN, 1);
    output_init(SD_CS_PIN, 1);

    spi_init(spi0, TFT_SPI_BAUDRATE);

    spi_set_format(
        spi0,
        8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST
    );

    gpio_set_function(
        SPI_SCK_PIN,
        GPIO_FUNC_SPI
    );

    gpio_set_function(
        SPI_MOSI_PIN,
        GPIO_FUNC_SPI
    );

    gpio_set_function(
        SPI_MISO_PIN,
        GPIO_FUNC_SPI
    );

    spi_ready = true;
}

static void begin_write(const tft_t *tft)
{
    gpio_put(TFT_CS_PIN, 1);
    gpio_put(TFT2_CS_PIN, 1);
    gpio_put(SD_CS_PIN, 1);

    gpio_set_function(
        SPI_MOSI_PIN,
        GPIO_FUNC_SPI
    );

    spi_set_baudrate(
        spi0,
        TFT_SPI_BAUDRATE
    );

    spi_set_format(
        spi0,
        8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST
    );

    gpio_put(tft->cs, 0);
}

static void end_write(const tft_t *tft)
{
    while (spi_is_busy(spi0)) {
        tight_loop_contents();
    }

    gpio_put(tft->cs, 1);
}

static void write_command(
    const tft_t *tft,
    uint8_t command
)
{
    gpio_put(tft->dc, 0);

    spi_write_blocking(
        spi0,
        &command,
        1
    );
}

static void write_data(
    const tft_t *tft,
    const uint8_t *data,
    uint32_t length
)
{
    gpio_put(tft->dc, 1);

    spi_write_blocking(
        spi0,
        data,
        length
    );
}

static void send_command(
    const tft_t *tft,
    uint8_t command,
    const uint8_t *data,
    uint32_t length
)
{
    begin_write(tft);

    write_command(tft, command);

    if (data != NULL && length > 0) {
        write_data(tft, data, length);
    }

    end_write(tft);
}

static void set_window(
    const tft_t *tft,
    uint16_t x0,
    uint16_t y0,
    uint16_t x1,
    uint16_t y1
)
{
    uint8_t columns[4] = {
        (uint8_t)(x0 >> 8),
        (uint8_t)x0,
        (uint8_t)(x1 >> 8),
        (uint8_t)x1
    };

    uint8_t rows[4] = {
        (uint8_t)(y0 >> 8),
        (uint8_t)y0,
        (uint8_t)(y1 >> 8),
        (uint8_t)y1
    };

    write_command(tft, 0x2A);
    write_data(tft, columns, 4);

    write_command(tft, 0x2B);
    write_data(tft, rows, 4);

    write_command(tft, 0x2C);
}

void tft_init(const tft_t *tft)
{
    spi_setup();

    output_init(tft->cs, 1);
    output_init(tft->dc, 1);
    output_init(tft->reset, 1);

    sleep_ms(10);

    gpio_put(tft->reset, 0);
    sleep_ms(20);

    gpio_put(tft->reset, 1);
    sleep_ms(120);

    send_command(tft, 0x01, NULL, 0);
    sleep_ms(150);

    send_command(tft, 0x28, NULL, 0);

    uint8_t pixel_format = 0x55;

    send_command(
        tft,
        0x3A,
        &pixel_format,
        1
    );

    uint8_t orientation = 0x48;

    send_command(
        tft,
        0x36,
        &orientation,
        1
    );

    send_command(tft, 0x11, NULL, 0);
    sleep_ms(120);

    send_command(tft, 0x13, NULL, 0);

    send_command(tft, 0x29, NULL, 0);
    sleep_ms(20);

    tft_clear(tft, TFT_BLACK);
}

void tft_fill_rect(
    const tft_t *tft,
    int x, int y,
    int w, int h,
    uint16_t color
)
{
    if (w <= 0 || h <= 0) {
        return;
    }

    if (x < 0) {
        w += x;
        x = 0;
    }

    if (y < 0) {
        h += y;
        y = 0;
    }

    if (x >= (int)TFT_WIDTH ||
        y >= (int)TFT_HEIGHT) {
        return;
    }

    if (x + w > (int)TFT_WIDTH) {
        w = TFT_WIDTH - x;
    }

    if (y + h > (int)TFT_HEIGHT) {
        h = TFT_HEIGHT - y;
    }

    if (w <= 0 || h <= 0) {
        return;
    }

    uint8_t buffer[256];

    for (uint32_t i = 0;
         i < sizeof(buffer);
         i += 2) {

        buffer[i] =
            (uint8_t)(color >> 8);

        buffer[i + 1] =
            (uint8_t)color;
    }

    begin_write(tft);

    set_window(
        tft,
        x,
        y,
        x + w - 1,
        y + h - 1
    );

    uint32_t remaining =
        (uint32_t)w * h * 2u;

    while (remaining > 0) {
        uint32_t count =
            remaining > sizeof(buffer)
            ? sizeof(buffer)
            : remaining;

        write_data(
            tft,
            buffer,
            count
        );

        remaining -= count;
    }

    end_write(tft);
}

void tft_clear(
    const tft_t *tft,
    uint16_t color
)
{
    tft_fill_rect(
        tft,
        0,
        0,
        TFT_WIDTH,
        TFT_HEIGHT,
        color
    );
}

void tft_draw_pixel(
    const tft_t *tft,
    int x, int y,
    uint16_t color
)
{
    if (x < 0 || y < 0 ||
        x >= (int)TFT_WIDTH ||
        y >= (int)TFT_HEIGHT) {
        return;
    }

    uint8_t pixel[2] = {
        (uint8_t)(color >> 8),
        (uint8_t)color
    };

    begin_write(tft);

    set_window(
        tft,
        x,
        y,
        x,
        y
    );

    write_data(tft, pixel, 2);

    end_write(tft);
}

void tft_draw_line(
    const tft_t *tft,
    int x0, int y0,
    int x1, int y1,
    uint16_t color
)
{
    if (y0 == y1) {
        int x = x0 < x1 ? x0 : x1;

        tft_fill_rect(
            tft,
            x,
            y0,
            abs(x1 - x0) + 1,
            1,
            color
        );

        return;
    }

    if (x0 == x1) {
        int y = y0 < y1 ? y0 : y1;

        tft_fill_rect(
            tft,
            x0,
            y,
            1,
            abs(y1 - y0) + 1,
            color
        );

        return;
    }

    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;

    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;

    int error = dx + dy;

    while (true) {
        tft_draw_pixel(
            tft,
            x0,
            y0,
            color
        );

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int e2 = 2 * error;

        if (e2 >= dy) {
            error += dy;
            x0 += sx;
        }

        if (e2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

static void draw_character(
    const tft_t *tft,
    int x,
    int y,
    char character,
    uint16_t fg,
    uint16_t bg,
    uint8_t scale
)
{
    if (scale == 0 || scale > 4) {
        return;
    }

    if (character >= 'a' &&
        character <= 'z') {

        character -= 'a' - 'A';
    }

    if (character < 32 ||
        character > 126) {

        character = '?';
    }

    int width = 6 * scale;
    int height = 8 * scale;

    if (x < 0 || y < 0 ||
        x + width > (int)TFT_WIDTH ||
        y + height > (int)TFT_HEIGHT) {
        return;
    }

    const uint8_t *glyph =
        font[(uint8_t)character - 32];

    uint8_t pixels[1536];

    uint32_t index = 0;

    for (int row = 0;
         row < height;
         row++) {

        int glyph_row = row / scale;

        for (int col = 0;
             col < width;
             col++) {

            int glyph_col = col / scale;

            bool active = false;

            if (glyph_col < 5 &&
                glyph_row < 7) {

                active =
                    (glyph[glyph_col] &
                    (1u << glyph_row)) != 0;
            }

            uint16_t color =
                active ? fg : bg;

            pixels[index++] =
                (uint8_t)(color >> 8);

            pixels[index++] =
                (uint8_t)color;
        }
    }

    begin_write(tft);

    set_window(
        tft,
        x,
        y,
        x + width - 1,
        y + height - 1
    );

    write_data(
        tft,
        pixels,
        index
    );

    end_write(tft);
}

void tft_draw_text(
    const tft_t *tft,
    int x,
    int y,
    const char *text,
    uint16_t fg,
    uint16_t bg,
    uint8_t scale
)
{
    if (text == NULL ||
        scale == 0 ||
        scale > 4) {
        return;
    }

    int start_x = x;

    int character_width = 6 * scale;
    int character_height = 8 * scale;

    while (*text != '\0') {
        if (*text == '\n') {
            x = start_x;
            y += character_height;

            text++;
            continue;
        }

        if (x + character_width >
            (int)TFT_WIDTH) {
            break;
        }

        if (y + character_height >
            (int)TFT_HEIGHT) {
            break;
        }

        draw_character(
            tft,
            x,
            y,
            *text,
            fg,
            bg,
            scale
        );

        x += character_width;

        text++;
    }
}

void tft_draw_image(
    const tft_t *tft,
    int x,
    int y,
    int w,
    int h,
    const uint8_t *pixels
)
{
    if (pixels == NULL ||
        x < 0 || y < 0 ||
        w <= 0 || h <= 0 ||
        x + w > (int)TFT_WIDTH ||
        y + h > (int)TFT_HEIGHT) {
        return;
    }

    begin_write(tft);

    set_window(
        tft,
        x,
        y,
        x + w - 1,
        y + h - 1
    );

    write_data(
        tft,
        pixels,
        (uint32_t)w * h * 2u
    );

    end_write(tft);
}