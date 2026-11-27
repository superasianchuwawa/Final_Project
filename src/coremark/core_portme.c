
#include "coremark.h"
#include "core_portme.h"

#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/clocks.h"

// 0 = Run CoreMark inside our profiler
// 1 = Run CoreMark independently

#ifndef COREMARK_STANDALONE
#define COREMARK_STANDALONE 0
#endif

#if !COREMARK_STANDALONE
#include "../measurement.h"
#endif

// ========================================
// CoreMark Configuration
// ========================================

// Default number of benchmark iterations

#ifndef ITERATIONS
#define ITERATIONS 1000
#endif

// Seeds control the initial CoreMark dataset.
// Keep the standard seeds for CRC validation.

#if SEED_METHOD == SEED_VOLATILE

#if VALIDATION_RUN

volatile ee_s32 seed1_volatile = 0x3415;
volatile ee_s32 seed2_volatile = 0x3415;
volatile ee_s32 seed3_volatile = 0x66;

#elif PROFILE_RUN

volatile ee_s32 seed1_volatile = 0x8;
volatile ee_s32 seed2_volatile = 0x8;
volatile ee_s32 seed3_volatile = 0x8;

#else

volatile ee_s32 seed1_volatile = 0;
volatile ee_s32 seed2_volatile = 0;
volatile ee_s32 seed3_volatile = 0x66;

#endif

// Number of iterations to execute
volatile ee_s32 seed4_volatile = ITERATIONS;

volatile ee_s32 seed5_volatile = 0;

#endif

// Execute CoreMark using one CPU context
ee_u32 default_num_contexts = 1;

// ========================================
// Timing Variables
// ========================================

// Stores the total execution time in microseconds
static uint32_t elapsed_us = 0;

#if COREMARK_STANDALONE

// Starting time for standalone mode
static uint32_t start_us = 0;

#endif

// ========================================
// Start Measurement
// ========================================

// CoreMark calls this function immediately
// before executing its timed workload.

// Run this function from SRAM to reduce
// unwanted Flash instruction accesses.

void __no_inline_not_in_flash_func(start_time)(void)
{
#if COREMARK_STANDALONE

    // Standalone CoreMark uses the hardware timer.
    start_us = timer_hw->timerawl;

#else

    // Our profiler resets the XIP counters
    // and records the starting time.
    measurement_coremark_start();

#endif
}

// ========================================
// Stop Measurement
// ========================================

// CoreMark calls this function immediately
// after completing its timed workload.

void __no_inline_not_in_flash_func(stop_time)(void)
{
#if COREMARK_STANDALONE

    // Calculate elapsed time using the hardware timer.
    elapsed_us = timer_hw->timerawl - start_us;

#else

    // Our profiler captures execution time,
    // XIP accesses, cache hits and cache misses.
    elapsed_us = measurement_coremark_stop();

#endif
}

// ========================================
// Return Execution Time
// ========================================

// CoreMark uses this function to retrieve
// the total benchmark execution time.

CORE_TICKS get_time(void)
{
    return (CORE_TICKS)elapsed_us;
}

// ========================================
// Convert Time to Seconds
// ========================================

// The RP2350 hardware timer counts microseconds.
// One second contains 1,000,000 microseconds.

secs_ret time_in_secs(CORE_TICKS ticks)
{
    return (secs_ret)((double)ticks / 1000000.0);
}

// ========================================
// Platform Initialization
// ========================================

// Prepare the hardware before running CoreMark.

void portable_init(
    core_portable *p,
    int *argc,
    char *argv[]
)
{
    // Command-line arguments are not used here.
    (void)argc;
    (void)argv;

#if COREMARK_STANDALONE

    // Initialize serial communication only
    // when running CoreMark independently.
    stdio_init_all();

    sleep_ms(3000);

#endif

    // Clear the previous execution time.
    elapsed_us = 0;

    // Verify that CoreMark uses correct data types.

    if (sizeof(ee_ptr_int) != sizeof(void *)) {

        printf("ERROR: Invalid pointer data type\n");
    }

    if (sizeof(ee_u32) != 4) {

        printf("ERROR: Invalid 32-bit data type\n");
    }

    // Mark the platform as initialized.
    p->portable_id = 1;
}

// ========================================
// Platform Finalization
// ========================================

// Called after CoreMark finishes and reports
// its performance and CRC validation results.

void portable_fini(core_portable *p)
{
    // Mark CoreMark as finished.
    p->portable_id = 0;

    // Do not print additional profiler results here.
    // Our display.c will handle that later.
}
