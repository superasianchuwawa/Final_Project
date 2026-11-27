#ifndef COREMARK_RUNNER_H
#define COREMARK_RUNNER_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t iterations;
    uint32_t total_us;

    float iterations_per_sec;
    float coremark_per_mhz;

    bool valid;
} coremark_result_t;

coremark_result_t benchmark_run_coremark(void);

#endif