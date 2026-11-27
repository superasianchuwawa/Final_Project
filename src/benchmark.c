#include "benchmark.h"
#include "pico.h"
#include <string.h>

static const uint32_t flash_data[MAX_WORDS]
    __attribute__((aligned(8))) = {
        10, 20, 30, 40
    };

static uint32_t sram_data[MAX_WORDS]
    __attribute__((aligned(8)));

void benchmark_prepare_data(void)
{
    memcpy(sram_data, flash_data, sizeof(sram_data));
}

const volatile uint32_t *benchmark_sram_data(void)
{
    return sram_data;
}

const volatile uint32_t *benchmark_flash_data(void)
{
    return flash_data;
}

uint32_t __no_inline_not_in_flash_func(benchmark_workload)(
    const volatile uint32_t *data,
    uint32_t words,
    uint32_t repeats
)
{
    uint32_t sum = 0;
    uint32_t acc1 = 0x12345678u;
    uint32_t acc2 = 0xABCDEF01u;

    uint32_t mask = words - 1u;

    for (uint32_t r = 0; r < repeats; r++) {
        uint32_t index = 0;

        for (uint32_t i = 0; i < words; i++) {
            uint32_t value = data[index];

            sum += value;

            acc1 += value * 31u;
            acc2 ^= value + acc1;

            acc1 = (acc1 << 7) | (acc1 >> 25);
            acc2 = (acc2 << 5) | (acc2 >> 27);

            acc1 ^= acc2 >> 3;
            acc2 *= 17u;

            index = (index + 65u) & mask;
        }
    }

    volatile uint32_t computed = acc1 ^ acc2;
    (void)computed;

    return sum;
}