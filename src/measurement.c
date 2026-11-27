#include "measurement.h"
#include "benchmark.h"

#include "pico/stdlib.h"
#include "pico/bootrom.h"

#include "hardware/timer.h"
#include "hardware/sync.h"
#include "hardware/structs/xip.h"

static uint32_t coremark_start_us;

static bool __no_inline_not_in_flash_func(measure_trial)(
    const volatile uint32_t *data,
    uint32_t words,
    memory_mode_t mode,
    benchmark_result_t *result
)
{
    uint32_t irq_state = save_and_disable_interrupts();

    if (mode != SRAM_DATA) {
        rom_flash_flush_cache();

        if (mode == FLASH_WARM) {
            benchmark_workload(data, words, 1);
        }
    }

    xip_ctrl_hw->ctr_hit = 0;
    xip_ctrl_hw->ctr_acc = 0;

    uint32_t start_us = timer_hw->timerawl;

    uint32_t checksum = benchmark_workload(data, words, 1);

    uint32_t elapsed_us = timer_hw->timerawl - start_us;

    uint32_t accesses = xip_ctrl_hw->ctr_acc;
    uint32_t hits = xip_ctrl_hw->ctr_hit;

    restore_interrupts(irq_state);

    if (checksum != BENCHMARK_CHECKSUM ||
        elapsed_us == 0 ||
        accesses == UINT32_MAX ||
        hits == UINT32_MAX ||
        hits > accesses) {
        return false;
    }

    uint32_t expected_accesses =
        (mode == SRAM_DATA) ? 0 : words;

    if (accesses != expected_accesses) {
        return false;
    }

    result->total_us += elapsed_us;
    result->accesses += accesses;
    result->hits += hits;

    return true;
}

benchmark_result_t measurement_run(
    memory_mode_t mode,
    uint32_t words
)
{
    benchmark_result_t result = {
        .mode = mode,
        .words = words
    };

    if (words < 4 || words > MAX_WORDS) {
        return result;
    }

    const volatile uint32_t *data;

    switch (mode) {
        case SRAM_DATA:
            data = benchmark_sram_data();
            break;

        case FLASH_COLD:
        case FLASH_WARM:
            data = benchmark_flash_data();
            break;

        default:
            return result;
    }

    for (uint32_t i = 0; i < BENCHMARK_TRIALS; i++) {
        if (!measure_trial(data, words, mode, &result)) {
            return result;
        }
    }

    result.valid = true;

    return result;
}

void measurement_coremark_start(void)
{
    coremark_start_us = timer_hw->timerawl;
}

uint32_t measurement_coremark_stop(void)
{
    return timer_hw->timerawl - coremark_start_us;
}