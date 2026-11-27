#include "ui.h"
#include "tft.h"

#include <stdio.h>
#include <string.h>

static const tft_t *screen = &tft2;

static const char *menu_items[UI_MENU_COUNT] = {
    "RUN MEMORY",
    "RUN COREMARK",
    "SAVE MEMORY",
    "SAVE COREMARK",
    "LOAD MEMORY",
    "LOAD COREMARK",
    "RUN MEDIA",
    "SAVE MEDIA",
    "LOAD MEDIA"
};

static const uint32_t sizes_kib[BENCHMARK_SIZE_COUNT] =
    BENCHMARK_SIZES_KIB;

static const uint16_t mode_colors[3] = {
    TFT_GREEN,
    TFT_ORANGE,
    TFT_CYAN
};

static const char *mode_names[3] = {
    "SRAM",
    "COLD",
    "WARM"
};

static void header(const char *title)
{
    tft_clear(screen, TFT_BLACK);

    tft_draw_text(
        screen, 10, 12,
        title,
        TFT_CYAN, TFT_BLACK, 2
    );

    tft_fill_rect(
        screen, 10, 38,
        220, 2, TFT_GRAY
    );
}

static void footer(const char *message)
{
    tft_fill_rect(
        screen, 10, 294,
        220, 1, TFT_GRAY
    );

    tft_draw_text(
        screen, 10, 305,
        message,
        TFT_GRAY, TFT_BLACK, 1
    );
}

static void text(
    int x,
    int y,
    const char *value,
    uint16_t color,
    uint8_t scale
)
{
    tft_draw_text(
        screen,
        x, y,
        value,
        color, TFT_BLACK,
        scale
    );
}

static void result_row(
    int y,
    const char *label,
    const char *value,
    uint16_t color
)
{
    text(10, y, label, TFT_GRAY, 1);
    uint8_t scale = strlen(value) <= (TFT_WIDTH - 10u) / 12u ? 2u : 1u;
    text(10, y + 12, value, color, scale);
}

static void draw_menu_item(uint32_t item, uint32_t selected)
{
    int y = 48 + (int)item * 26;
    uint16_t bg = item == selected ? TFT_NAVY : TFT_BLACK;
    uint16_t fg = item == selected ? TFT_CYAN : TFT_WHITE;
    tft_fill_rect(screen, 10, y, 220, 24, bg);
    tft_draw_text(screen, 15, y + 4, menu_items[item], fg, bg, 2);
}

void ui_show_menu(uint32_t selected)
{
    static bool menu_initialized;
    static uint32_t previous;
    screen = &tft1;

    if (selected >= UI_MENU_COUNT) {
        return;
    }

    if (!menu_initialized) {
        header("MEMQUEST");
        for (uint32_t i = 0; i < UI_MENU_COUNT; i++) {
            draw_menu_item(i, selected);
        }
        footer("POT 1: SELECT  BUTTON: OK");
        menu_initialized = true;
    } else if (previous != selected) {
        draw_menu_item(previous, selected);
        draw_menu_item(selected, selected);
    }

    previous = selected;
}

void ui_show_running(const char *name)
{
    screen = &tft2;

    header(name);

    text(10, 110, "RUNNING...", TFT_YELLOW, 3);
    text(10, 165, "PLEASE WAIT", TFT_WHITE, 2);

    footer("BENCHMARK ACTIVE");
}

static float metric_value(
    const benchmark_result_t *result,
    ui_memory_view_t view
)
{
    if (!result->valid || result->total_us == 0) {
        return 0.0f;
    }

    switch (view) {
        case UI_THROUGHPUT:
            return (float)result->words *
                   4.0f *
                   BENCHMARK_TRIALS /
                   result->total_us;

        case UI_RUNTIME:
            return (float)result->total_us /
                   BENCHMARK_TRIALS;

        case UI_CACHE_HITS:
            if (result->accesses == 0) {
                return 0.0f;
            }

            return 100.0f *
                   result->hits /
                   result->accesses;

        default:
            return 0.0f;
    }
}

static void draw_memory_table(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3]
)
{
    header("MEMORY RESULTS");

    text(5, 48, "KIB", TFT_WHITE, 1);
    text(30, 48, "MODE", TFT_WHITE, 1);
    text(70, 48, "US", TFT_WHITE, 1);
    text(125, 48, "MB/S", TFT_WHITE, 1);
    text(184, 48, "HIT%", TFT_WHITE, 1);

    char buffer[32];

    for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
        for (uint32_t m = 0; m < 3; m++) {

            const benchmark_result_t *r = &results[i][m];

            int y = 64 + (i * 3 + m) * 14;

            snprintf(
                buffer, sizeof(buffer),
                "%lu", (unsigned long)sizes_kib[i]
            );

            text(5, y, buffer, TFT_WHITE, 1);

            text(
                30, y,
                mode_names[m],
                mode_colors[m], 1
            );

            if (!r->valid) {
                text(70, y, "INVALID", TFT_RED, 1);
                continue;
            }

            snprintf(
                buffer, sizeof(buffer),
                "%.1f",
                metric_value(r, UI_RUNTIME)
            );

            text(70, y, buffer, TFT_WHITE, 1);

            snprintf(
                buffer, sizeof(buffer),
                "%.1f",
                metric_value(r, UI_THROUGHPUT)
            );

            text(125, y, buffer, TFT_WHITE, 1);

            if (m == SRAM_DATA || r->accesses == 0) {
                text(184, y, "N/A", TFT_GRAY, 1);
            } else {
                snprintf(
                    buffer, sizeof(buffer),
                    "%.1f",
                    metric_value(r, UI_CACHE_HITS)
                );

                text(184, y, buffer, TFT_WHITE, 1);
            }
        }
    }

    footer("POT 2: GRAPH  BACK: MENU");
}

static void draw_memory_graph(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3],
    ui_memory_view_t view
)
{
    const int left = 42;
    const int right = 225;
    const int top = 65;
    const int bottom = 230;

    float maximum = 0.0f;

    char buffer[32];

    switch (view) {
        case UI_THROUGHPUT:
            header("THROUGHPUT");
            text(10, 48, "MB/S", TFT_WHITE, 1);
            break;

        case UI_RUNTIME:
            header("RUNTIME");
            text(10, 48, "US", TFT_WHITE, 1);
            break;

        case UI_CACHE_HITS:
            header("CACHE HIT RATE");
            text(10, 48, "PERCENT", TFT_WHITE, 1);
            break;

        default:
            return;
    }

    if (view == UI_CACHE_HITS) {
        maximum = 100.0f;
    } else {
        for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
            for (uint32_t m = 0; m < 3; m++) {
                float value = metric_value(
                    &results[i][m], view
                );

                if (value > maximum) {
                    maximum = value;
                }
            }
        }

        maximum *= 1.1f;
    }

    if (maximum <= 0.0f) {
        maximum = 1.0f;
    }

    for (int i = 0; i <= 4; i++) {
        int y = bottom - i * (bottom - top) / 4;

        snprintf(
            buffer, sizeof(buffer),
            "%.0f", maximum * i / 4.0f
        );

        text(2, y - 4, buffer, TFT_GRAY, 1);

        tft_draw_line(
            screen,
            left, y,
            right, y,
            TFT_GRAY
        );
    }

    tft_draw_line(
        screen, left, top,
        left, bottom, TFT_WHITE
    );

    tft_draw_line(
        screen, left, bottom,
        right, bottom, TFT_WHITE
    );

    for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
        int x = left +
            i * (right - left) /
            (BENCHMARK_SIZE_COUNT - 1);

        snprintf(
            buffer, sizeof(buffer),
            "%lu", (unsigned long)sizes_kib[i]
        );

        text(x - 6, bottom + 8, buffer, TFT_WHITE, 1);
    }

    text(105, 250, "KIB LOG2", TFT_WHITE, 1);

    for (uint32_t m = 0; m < 3; m++) {
        if (view == UI_CACHE_HITS && m == SRAM_DATA) {
            continue;
        }

        int previous_x = 0;
        int previous_y = 0;

        bool have_previous = false;

        for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
            const benchmark_result_t *r = &results[i][m];

            if (!r->valid ||
                r->total_us == 0 ||
                (view == UI_CACHE_HITS && r->accesses == 0)) {

                have_previous = false;
                continue;
            }

            float value = metric_value(r, view);

            if (value > maximum) {
                value = maximum;
            }

            int x = left +
                i * (right - left) /
                (BENCHMARK_SIZE_COUNT - 1);

            int y = bottom -
                (int)(value / maximum * (bottom - top));

            if (have_previous) {
                tft_draw_line(
                    screen,
                    previous_x, previous_y,
                    x, y,
                    mode_colors[m]
                );
            }

            tft_fill_rect(
                screen, x - 2, y - 2,
                5, 5, mode_colors[m]
            );

            previous_x = x;
            previous_y = y;

            have_previous = true;
        }
    }

    if (view != UI_CACHE_HITS) {
        text(10, 275, "SRAM", TFT_GREEN, 1);
    }

    text(85, 275, "COLD", TFT_ORANGE, 1);
    text(160, 275, "WARM", TFT_CYAN, 1);

    footer("POT 2: GRAPH  BACK: MENU");
}

void ui_show_memory(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3],
    ui_memory_view_t view
)
{
    screen = &tft2;

    if (view == UI_TABLE) {
        draw_memory_table(results);
    } else {
        draw_memory_graph(results, view);
    }
}

void ui_show_coremark(const coremark_result_t *result)
{
    screen = &tft2;

    header("COREMARK");

    char buffer[32];

    snprintf(
        buffer, sizeof(buffer),
        "%.3f", result->iterations_per_sec
    );

    result_row(50, "ITERATIONS/SEC", buffer, TFT_CYAN);

    snprintf(
        buffer, sizeof(buffer),
        "%.3f", result->coremark_per_mhz
    );

    result_row(95, "COREMARK/MHZ", buffer, TFT_GREEN);

    snprintf(
        buffer, sizeof(buffer),
        "%lu", (unsigned long)result->iterations
    );

    result_row(140, "ITERATIONS", buffer, TFT_WHITE);

    snprintf(
        buffer, sizeof(buffer),
        "%.3f S", result->total_us / 1000000.0f
    );

    result_row(185, "RUNTIME", buffer, TFT_WHITE);

    result_row(
        230,
        "VALIDATION",
        result->valid ? "PASS" : "FAIL",
        result->valid ? TFT_GREEN : TFT_RED
    );

    footer("BACK: MENU");
}

void ui_show_media(const media_result_t *result)
{
    screen = &tft2;

    header("MEDIA RESULTS");

    char buffer[40];

    snprintf(
        buffer, sizeof(buffer),
        "%.2f / %u",
        result->average_fps,
        MEDIA_FPS
    );

    result_row(46, "AVERAGE / TARGET FPS", buffer, TFT_CYAN);

    snprintf(
        buffer, sizeof(buffer),
        "%lu / %lu",
        (unsigned long)result->frames_played,
        (unsigned long)result->frames_total
    );

    result_row(84, "PLAYED / TOTAL", buffer, TFT_WHITE);

    snprintf(
        buffer, sizeof(buffer),
        "%lu / %lu",
        (unsigned long)result->frames_dropped,
        (unsigned long)result->frames_late
    );

    result_row(
        122,
        "DROPPED / LATE",
        buffer,
        result->frames_dropped || result->frames_late
            ? TFT_ORANGE : TFT_GREEN
    );

    snprintf(
        buffer, sizeof(buffer),
        "%lu",
        (unsigned long)result->audio_underruns
    );

    result_row(
        160,
        "MISSING AUDIO SAMPLES",
        buffer,
        result->audio_underruns ? TFT_ORANGE : TFT_GREEN
    );

    snprintf(
        buffer, sizeof(buffer),
        "%.3f MB/S",
        result->sd_mbps
    );

    result_row(198, "SD THROUGHPUT", buffer, TFT_WHITE);

    if (result->error != 0) {
        snprintf(
            buffer, sizeof(buffer),
            "ERROR: %d", result->error
        );
    } else if (result->stopped) {
        snprintf(buffer, sizeof(buffer), "STOPPED");
    } else {
        snprintf(
            buffer, sizeof(buffer),
            "%s", result->valid ? "COMPLETE" : "FAILED"
        );
    }

    result_row(
        236,
        "STATUS",
        buffer,
        result->valid ? TFT_GREEN : TFT_RED
    );

    footer("BACK: MENU");
}

void ui_show_message(
    const char *title,
    const char *message,
    bool success
)
{
    screen = &tft2;

    header(title);

    text(
        10, 110,
        success ? "SUCCESS" : "FAILED",
        success ? TFT_GREEN : TFT_RED,
        3
    );

    text(10, 160, message, TFT_WHITE, 2);

    footer("BACK: MENU");
}