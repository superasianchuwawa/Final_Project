#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"

#include "config.h"
#include "benchmark.h"
#include "measurement.h"
#include "coremark_runner.h"
#include "tft.h"
#include "joystick.h"
#include "ui.h"
#include "storage.h"
#include "media.h"

typedef enum {
    PAGE_MENU,
    PAGE_MEMORY,
    PAGE_COREMARK,
    PAGE_MEDIA,
    PAGE_MESSAGE
} page_t;

static page_t page = PAGE_MENU;

static benchmark_result_t memory_results[BENCHMARK_SIZE_COUNT][3];
static coremark_result_t coremark_result;
static media_result_t media_result;

static const uint32_t sizes_kib[BENCHMARK_SIZE_COUNT] =
    BENCHMARK_SIZES_KIB;

static uint32_t selected;
static uint32_t memory_view;

static bool sd_ready;
static bool memory_available;
static bool coremark_available;
static bool media_available;

static uint32_t stable_option(
    uint16_t value,
    uint32_t count,
    uint32_t current
)
{
    uint32_t next = joystick_option(value, count);

    if (next > current &&
        value < (current + 1u) * 4096u / count + 32u) {
        return current;
    }

    if (next < current &&
        value + 32u >= current * 4096u / count) {
        return current;
    }

    return next;
}

static void return_to_menu(void)
{
    page = PAGE_MENU;

    joystick_state_t input = joystick_read();

    selected = joystick_option(input.x, UI_MENU_COUNT);

    ui_show_menu(selected);
}

static void show_memory(void)
{
    joystick_state_t input = joystick_read();

    memory_view = joystick_option(
        input.y, UI_MEMORY_VIEW_COUNT
    );

    page = PAGE_MEMORY;

    ui_show_memory(
        memory_results,
        (ui_memory_view_t)memory_view
    );
}

static void show_coremark(void)
{
    page = PAGE_COREMARK;

    ui_show_coremark(&coremark_result);

    joystick_read();
}

static void show_media(void)
{
    page = PAGE_MEDIA;

    ui_show_media(&media_result);

    joystick_read();
}

static void show_message(
    const char *title,
    const char *message,
    bool success
)
{
    page = PAGE_MESSAGE;

    ui_show_message(title, message, success);

    joystick_read();
}

static void run_memory(void)
{
    ui_show_running("MEMORY BENCHMARK");

    printf("\nRunning memory benchmark...\n");

    for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
        uint32_t words = sizes_kib[i] * 1024u / 4u;

        for (uint32_t mode = SRAM_DATA;
             mode <= FLASH_WARM;
             mode++) {

            memory_results[i][mode] =
                measurement_run((memory_mode_t)mode, words);
        }
    }

    memory_available = true;

    printf("Mode: 0=SRAM, 1=COLD, 2=PRE-READ\n");
    printf("KiB Mode Mean_us MB/s Hit_pct Valid\n");
    for (uint32_t i = 0; i < BENCHMARK_SIZE_COUNT; i++) {
        for (uint32_t m = 0; m < 3; m++) {
            const benchmark_result_t *r = &memory_results[i][m];
            printf("%lu %lu ", (unsigned long)sizes_kib[i], (unsigned long)m);
            if (!r->valid || r->total_us == 0) {
                printf("INVALID\n");
                continue;
            }
            printf("%.2f %.2f ", (float)r->total_us / BENCHMARK_TRIALS,
                   (float)r->words * 4.0f * BENCHMARK_TRIALS / r->total_us);
            if (r->accesses) {
                printf("%.2f ", 100.0f * r->hits / r->accesses);
            } else {
                printf("N/A ");
            }
            printf("YES\n");
        }
    }
    printf("Memory benchmark complete.\n");

    show_memory();
}

static void run_coremark(void)
{
    ui_show_running("COREMARK");

    printf("\nRunning CoreMark...\n");

    coremark_result = benchmark_run_coremark();

    coremark_available = coremark_result.valid;

    printf("CoreMark complete.\n");

    show_coremark();
}

static void run_media(void)
{
    if (!sd_ready) {
        show_message("MEDIA", "SD NOT READY", false);
        return;
    }

    ui_show_running("MEDIA BENCHMARK");

    printf("\nRunning media benchmark...\n");

    media_result = media_run();

    media_available = media_result.valid;

    printf("Total frames: %lu\n",
           (unsigned long)media_result.frames_total);

    printf("Played frames: %lu\n",
           (unsigned long)media_result.frames_played);

    printf("Dropped frames: %lu\n",
           (unsigned long)media_result.frames_dropped);

    printf("Late frames: %lu\n",
           (unsigned long)media_result.frames_late);

    printf("Audio underrun samples: %lu\n",
           (unsigned long)media_result.audio_underruns);

    printf("Average FPS: %.2f\n",
           media_result.average_fps);

    printf("SD throughput: %.3f MB/s\n",
           media_result.sd_mbps);

    printf("Error: %d\n", media_result.error);

    show_media();
}

static void storage_action(ui_menu_item_t action)
{
    if (!sd_ready) {
        show_message("SD CARD", "SD NOT READY", false);
        return;
    }

    FRESULT status;
    char message[32];

    switch (action) {
        case MENU_SAVE_MEMORY:

            if (!memory_available) {
                show_message(
                    "SAVE MEMORY",
                    "RUN TEST FIRST",
                    false
                );
                return;
            }

            status = storage_save_memory(memory_results);

            if (status == FR_OK) {
                show_message(
                    "SAVE MEMORY",
                    "MEMORY.CSV",
                    true
                );
                return;
            }

            break;

        case MENU_SAVE_COREMARK:

            if (!coremark_available) {
                show_message(
                    "SAVE COREMARK",
                    "NO VALID RESULT",
                    false
                );
                return;
            }

            status = storage_save_coremark(&coremark_result);

            if (status == FR_OK) {
                show_message(
                    "SAVE COREMARK",
                    "COREMARK.CSV",
                    true
                );
                return;
            }

            break;

        case MENU_SAVE_MEDIA:

            if (!media_available) {
                show_message(
                    "SAVE MEDIA",
                    "NO VALID RESULT",
                    false
                );
                return;
            }

            status = storage_save_media(&media_result);

            if (status == FR_OK) {
                show_message(
                    "SAVE MEDIA",
                    "MEDIA.CSV",
                    true
                );
                return;
            }

            break;

        case MENU_LOAD_MEMORY:

            status = storage_load_memory(memory_results);

            if (status == FR_OK) {
                memory_available = true;
                show_memory();
                return;
            }

            break;

        case MENU_LOAD_COREMARK:

            status = storage_load_coremark(&coremark_result);

            if (status == FR_OK) {
                coremark_available = coremark_result.valid;
                show_coremark();
                return;
            }

            break;

        case MENU_LOAD_MEDIA:

            status = storage_load_media(&media_result);

            if (status == FR_OK) {
                media_available = media_result.valid;
                show_media();
                return;
            }

            break;

        default:
            return;
    }

    snprintf(
        message, sizeof(message),
        "SD ERROR: %d", status
    );

    printf("%s\n", message);

    show_message("SD CARD", message, false);
}

static void execute_menu(ui_menu_item_t action)
{
    switch (action) {
        case MENU_RUN_MEMORY:
            run_memory();
            break;

        case MENU_RUN_COREMARK:
            run_coremark();
            break;

        case MENU_RUN_MEDIA:
            run_media();
            break;

        case MENU_SAVE_MEMORY:
        case MENU_SAVE_COREMARK:
        case MENU_SAVE_MEDIA:
        case MENU_LOAD_MEMORY:
        case MENU_LOAD_COREMARK:
        case MENU_LOAD_MEDIA:
            storage_action(action);
            break;

        default:
            break;
    }
}

int main(void)
{
    stdio_init_all();
    sleep_ms(3000);

    benchmark_prepare_data();

    tft_init(&tft1);
    tft_init(&tft2);

    joystick_init();

    FRESULT status = storage_init();

    sd_ready = status == FR_OK;

    tft_draw_text(
        &tft2, 10, 20,
        "MEMQUEST",
        TFT_CYAN, TFT_BLACK, 3
    );

    tft_draw_text(
        &tft2, 10, 100,
        "SYSTEM READY",
        TFT_GREEN, TFT_BLACK, 2
    );

    tft_draw_text(
        &tft2, 10, 140,
        sd_ready ? "SD READY" : "SD NOT READY",
        sd_ready ? TFT_GREEN : TFT_RED,
        TFT_BLACK, 2
    );

    printf("\nMEMQUEST INITIALIZED\n");

    printf("CPU Frequency: %.2f MHz\n",
           clock_get_hz(clk_sys) / 1000000.0f);

    printf("SD Mount Result: %d\n", status);

    printf("1: Run Memory\n");
    printf("2: Run CoreMark\n");
    printf("3: Save Memory\n");
    printf("4: Save CoreMark\n");
    printf("5: Load Memory\n");
    printf("6: Load CoreMark\n");
    printf("7: Run Media\n");
    printf("8: Save Media\n");
    printf("9: Load Media\n");
    printf("B: Back\n");

    return_to_menu();

    while (1) {
        joystick_state_t input = joystick_read();

        int key = getchar_timeout_us(0);

        bool back =
            input.back || key == 'b' || key == 'B';

        switch (page) {
            case PAGE_MENU: {
                uint32_t next = stable_option(
                    input.x,
                    UI_MENU_COUNT,
                    selected
                );

                if (next != selected) {
                    selected = next;
                    ui_show_menu(selected);
                }

                if (key >= '1' && key <= '9') {
                    selected = (uint32_t)(key - '1');
                    ui_show_menu(selected);
                    execute_menu((ui_menu_item_t)selected);
                } else if (input.select) {
                    execute_menu(
                        (ui_menu_item_t)selected
                    );
                }

                break;
            }

            case PAGE_MEMORY: {
                if (back) {
                    return_to_menu();
                    break;
                }

                uint32_t next = stable_option(
                    input.y,
                    UI_MEMORY_VIEW_COUNT,
                    memory_view
                );

                if (next != memory_view) {
                    memory_view = next;

                    ui_show_memory(
                        memory_results,
                        (ui_memory_view_t)memory_view
                    );
                }

                break;
            }

            case PAGE_COREMARK:
            case PAGE_MEDIA:
            case PAGE_MESSAGE:

                if (back) {
                    return_to_menu();
                }

                break;
        }

        sleep_ms(20);
    }
}