#ifndef STORAGE_H
#define STORAGE_H

#include "fatfs/ff.h"
#include "config.h"
#include "measurement.h"
#include "coremark_runner.h"
#include "media.h"

FRESULT storage_init(void);

FRESULT storage_save_memory(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3]
);

FRESULT storage_load_memory(
    benchmark_result_t results[BENCHMARK_SIZE_COUNT][3]
);

FRESULT storage_save_coremark(
    const coremark_result_t *result
);

FRESULT storage_load_coremark(
    coremark_result_t *result
);

FRESULT storage_save_media(
    const media_result_t *result
);

FRESULT storage_load_media(
    media_result_t *result
);

FRESULT storage_open_read(
    FIL *file,
    const char *path
);

#endif