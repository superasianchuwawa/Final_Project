#ifndef UI_H
#define UI_H

#include <stdint.h>
#include <stdbool.h>

#include "config.h"
#include "measurement.h"
#include "coremark_runner.h"
#include "media.h"

#define UI_MENU_COUNT 9u
#define UI_MEMORY_VIEW_COUNT 4u

typedef enum {
    MENU_RUN_MEMORY,
    MENU_RUN_COREMARK,
    MENU_SAVE_MEMORY,
    MENU_SAVE_COREMARK,
    MENU_LOAD_MEMORY,
    MENU_LOAD_COREMARK,
    MENU_RUN_MEDIA,
    MENU_SAVE_MEDIA,
    MENU_LOAD_MEDIA
} ui_menu_item_t;

typedef enum {
    UI_TABLE,
    UI_THROUGHPUT,
    UI_RUNTIME,
    UI_CACHE_HITS
} ui_memory_view_t;

void ui_show_menu(uint32_t selected);

void ui_show_running(const char *name);

void ui_show_memory(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3],
    ui_memory_view_t view
);

void ui_show_coremark(const coremark_result_t *result);

void ui_show_media(const media_result_t *result);

void ui_show_message(
    const char *title,
    const char *message,
    bool success
);

#endif