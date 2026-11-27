#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stdint.h>
#include "config.h"

void benchmark_prepare_data(void);

const volatile uint32_t *benchmark_sram_data(void);

const volatile uint32_t *benchmark_flash_data(void);

uint32_t benchmark_workload(
    const volatile uint32_t *data,
    uint32_t words,
    uint32_t repeats
);

#endif