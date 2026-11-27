#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef enum {
    SRAM_DATA,
    FLASH_COLD,
    FLASH_WARM
} memory_mode_t;

typedef struct {
    memory_mode_t mode;
    uint32_t words;

    uint32_t total_us;
    uint32_t accesses;
    uint32_t hits;

    bool valid;
} benchmark_result_t;

benchmark_result_t measurement_run(
    memory_mode_t mode,
    uint32_t words
);

void measurement_coremark_start(void);

uint32_t measurement_coremark_stop(void);

#endif