#include "coremark_runner.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "hardware/clocks.h"

static bool coremark_validated;
static uint32_t reported_iterations;

static int coremark_report(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    if (strcmp(format, "Iterations       : %lu\n") == 0) {
        va_list copy;
        va_copy(copy, args);

        reported_iterations =
            (uint32_t)va_arg(copy, unsigned long);

        va_end(copy);
    }

    if (strncmp(format, "CoreMark 1.0 :", 14) == 0) {
        coremark_validated = true;
    }

    int ret = vprintf(format, args);

    va_end(args);

    return ret;
}

#define main coremark_entry
#define printf coremark_report

#include "coremark/core_main.c"

#undef printf
#undef main

coremark_result_t benchmark_run_coremark(void)
{
    coremark_result_t result = {0};

    coremark_validated = false;
    reported_iterations = 0;

    uint32_t clock_hz = clock_get_hz(clk_sys);

    coremark_entry();

    result.iterations = reported_iterations;
    result.total_us = get_time();

    if (result.total_us > 0 && clock_hz > 0) {
        result.iterations_per_sec =
            (float)result.iterations * 1000000.0f
            / result.total_us;

        result.coremark_per_mhz =
            result.iterations_per_sec
            / (clock_hz / 1000000.0f);
    }

    result.valid =
        coremark_validated &&
        result.iterations > 0 &&
        result.total_us >= 10000000u &&
        clock_hz > 0;

    return result;
}