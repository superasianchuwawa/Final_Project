#include "storage.h"

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/clocks.h"

#define MEMORY_FILE    "0:/MEMORY.CSV"
#define COREMARK_FILE  "0:/COREMARK.CSV"
#define MEDIA_RESULTS_FILE "0:/MEDIA.CSV"

#define MEMORY_HEADER \
    "size_kib,mode,words,total_us,accesses,hits,valid"

#define COREMARK_HEADER \
    "iterations,total_us,clock_hz,valid"

#define MEDIA_HEADER \
    "frames_total,frames_played,frames_dropped,frames_late," \
    "audio_underruns,bytes_read,total_us,sd_read_us," \
    "stopped,valid,error"

static FATFS filesystem;
static bool sd_fast;

static const uint32_t sizes_kib[BENCHMARK_SIZE_COUNT] =
    BENCHMARK_SIZES_KIB;

void init_spi_sdcard(void)
{
    gpio_init(SD_CS_PIN);
    gpio_put(SD_CS_PIN, 1);
    gpio_set_dir(SD_CS_PIN, GPIO_OUT);

    gpio_put(TFT_CS_PIN, 1);
    gpio_put(TFT2_CS_PIN, 1);

    sd_fast = false;
    spi_init(spi0, 400000);

    spi_set_format(
        spi0, 8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST
    );

    gpio_set_function(SPI_MISO_PIN, GPIO_FUNC_SPI);
    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(SPI_SCK_PIN, GPIO_FUNC_SPI);

    gpio_pull_up(SPI_MISO_PIN);

    /* Initial clocks with all chip selects high and MOSI high. */
    const uint8_t idle_clocks[10] = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF
    };
    spi_write_blocking(spi0, idle_clocks, sizeof(idle_clocks));
}

void disable_sdcard(void)
{
    gpio_put(SD_CS_PIN, 1);

    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SPI);
    spi_set_baudrate(spi0, sd_fast ? TFT_SPI_BAUDRATE : 400000u);

    uint8_t dummy = 0xFF;

    spi_write_blocking(spi0, &dummy, 1);

    gpio_put(SPI_MOSI_PIN, 1);
    gpio_set_dir(SPI_MOSI_PIN, GPIO_OUT);
    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SIO);
}

void enable_sdcard(void)
{
    gpio_put(TFT_CS_PIN, 1);
    gpio_put(TFT2_CS_PIN, 1);

    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SPI);
    spi_set_baudrate(spi0, sd_fast ? TFT_SPI_BAUDRATE : 400000u);

    gpio_put(SD_CS_PIN, 0);
}

void sdcard_io_high_speed(void)
{
    sd_fast = true;
    spi_set_baudrate(spi0, TFT_SPI_BAUDRATE);
}

void init_sdcard_io(void)
{
    init_spi_sdcard();
    disable_sdcard();
}

static void prepare_bus(void)
{
    gpio_put(TFT_CS_PIN, 1);
    gpio_put(TFT2_CS_PIN, 1);
    gpio_put(SD_CS_PIN, 1);

    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SPI);

    spi_set_format(
        spi0, 8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST
    );

    spi_set_baudrate(spi0, sd_fast ? TFT_SPI_BAUDRATE : 400000u);
}

static FRESULT write_line(
    FIL *file,
    const char *line
)
{
    UINT written = 0;
    UINT length = strlen(line);

    FRESULT status =
        f_write(file, line, length, &written);

    if (status != FR_OK) {
        return status;
    }

    return written == length ? FR_OK : FR_DISK_ERR;
}

static FRESULT read_line(
    FIL *file,
    char *line,
    UINT capacity
)
{
    UINT index = 0;

    while (index < capacity - 1) {
        char c;
        UINT count;

        FRESULT status =
            f_read(file, &c, 1, &count);

        if (status != FR_OK) {
            return status;
        }

        if (count == 0 || c == '\n') {
            break;
        }

        if (c != '\r') {
            line[index++] = c;
        }
    }

    line[index] = '\0';

    if (index == 0 || index == capacity - 1) {
        return FR_INT_ERR;
    }

    return FR_OK;
}

static FRESULT check_header(
    FIL *file,
    const char *expected
)
{
    char line[256];

    FRESULT status =
        read_line(file, line, sizeof(line));

    if (status != FR_OK) {
        return status;
    }

    return strcmp(line, expected) == 0
        ? FR_OK : FR_INT_ERR;
}

static FRESULT close_file(
    FIL *file,
    FRESULT status
)
{
    FRESULT close_status = f_close(file);

    return status == FR_OK ? close_status : status;
}

FRESULT storage_init(void)
{
    init_sdcard_io();

    return f_mount(&filesystem, "0:", 1);
}

FRESULT storage_open_read(
    FIL *file,
    const char *path
)
{
    prepare_bus();

    return f_open(file, path, FA_READ);
}

FRESULT storage_save_memory(
    const benchmark_result_t results[BENCHMARK_SIZE_COUNT][3]
)
{
    FIL file;
    char line[128];

    prepare_bus();

    FRESULT status = f_open(
        &file,
        MEMORY_FILE,
        FA_CREATE_ALWAYS | FA_WRITE
    );

    if (status != FR_OK) {
        return status;
    }

    status = write_line(&file, MEMORY_HEADER "\n");

    for (uint32_t i = 0;
         i < BENCHMARK_SIZE_COUNT && status == FR_OK;
         i++) {

        for (uint32_t m = 0;
             m < 3 && status == FR_OK;
             m++) {

            const benchmark_result_t *r = &results[i][m];

            snprintf(
                line, sizeof(line),
                "%lu,%lu,%lu,%lu,%lu,%lu,%u\n",
                (unsigned long)sizes_kib[i],
                (unsigned long)m,
                (unsigned long)r->words,
                (unsigned long)r->total_us,
                (unsigned long)r->accesses,
                (unsigned long)r->hits,
                (unsigned int)r->valid
            );

            status = write_line(&file, line);
        }
    }

    return close_file(&file, status);
}

FRESULT storage_load_memory(
    benchmark_result_t results[BENCHMARK_SIZE_COUNT][3]
)
{
    FIL file;
    char line[128];

    benchmark_result_t loaded[BENCHMARK_SIZE_COUNT][3] = {0};

    FRESULT status =
        storage_open_read(&file, MEMORY_FILE);

    if (status != FR_OK) {
        return status;
    }

    status = check_header(&file, MEMORY_HEADER);

    for (uint32_t i = 0;
         i < BENCHMARK_SIZE_COUNT && status == FR_OK;
         i++) {

        for (uint32_t m = 0;
             m < 3 && status == FR_OK;
             m++) {

            status = read_line(
                &file, line, sizeof(line)
            );

            if (status != FR_OK) {
                break;
            }

            unsigned long size;
            unsigned long mode;
            unsigned long words;
            unsigned long total_us;
            unsigned long accesses;
            unsigned long hits;
            unsigned int valid;

            int fields = sscanf(
                line,
                "%lu,%lu,%lu,%lu,%lu,%lu,%u",
                &size,
                &mode,
                &words,
                &total_us,
                &accesses,
                &hits,
                &valid
            );

            if (fields != 7 ||
                size != sizes_kib[i] ||
                mode != m ||
                words != size * 256u ||
                hits > accesses ||
                valid > 1 ||
                (valid && (total_us == 0 ||
                    accesses != (m == SRAM_DATA ? 0ul : words * BENCHMARK_TRIALS)))) {

                status = FR_INT_ERR;
                break;
            }

            loaded[i][m] = (benchmark_result_t) {
                .mode = (memory_mode_t)mode,
                .words = words,
                .total_us = total_us,
                .accesses = accesses,
                .hits = hits,
                .valid = valid != 0
            };
        }
    }

    status = close_file(&file, status);

    if (status == FR_OK) {
        memcpy(results, loaded, sizeof(loaded));
    }

    return status;
}

FRESULT storage_save_coremark(
    const coremark_result_t *result
)
{
    FIL file;
    char line[128];

    prepare_bus();

    FRESULT status = f_open(
        &file,
        COREMARK_FILE,
        FA_CREATE_ALWAYS | FA_WRITE
    );

    if (status != FR_OK) {
        return status;
    }

    status = write_line(&file, COREMARK_HEADER "\n");

    if (status == FR_OK) {
        snprintf(
            line, sizeof(line),
            "%lu,%lu,%lu,%u\n",
            (unsigned long)result->iterations,
            (unsigned long)result->total_us,
            (unsigned long)clock_get_hz(clk_sys),
            (unsigned int)result->valid
        );

        status = write_line(&file, line);
    }

    return close_file(&file, status);
}

FRESULT storage_load_coremark(
    coremark_result_t *result
)
{
    FIL file;
    char line[128];

    FRESULT status =
        storage_open_read(&file, COREMARK_FILE);

    if (status != FR_OK) {
        return status;
    }

    status = check_header(&file, COREMARK_HEADER);

    if (status == FR_OK) {
        status = read_line(
            &file, line, sizeof(line)
        );
    }

    unsigned long iterations = 0;
    unsigned long total_us = 0;
    unsigned long clock_hz = 0;
    unsigned int valid = 0;

    if (status == FR_OK) {
        int fields = sscanf(
            line,
            "%lu,%lu,%lu,%u",
            &iterations,
            &total_us,
            &clock_hz,
            &valid
        );

        if (fields != 4 ||
            iterations == 0 ||
            total_us == 0 ||
            clock_hz == 0 ||
            valid > 1 ||
            (valid && total_us < 10000000ul)) {

            status = FR_INT_ERR;
        }
    }

    status = close_file(&file, status);

    if (status != FR_OK) {
        return status;
    }

    result->iterations = iterations;
    result->total_us = total_us;

    result->iterations_per_sec =
        (float)iterations * 1000000.0f / total_us;

    result->coremark_per_mhz =
        result->iterations_per_sec /
        (clock_hz / 1000000.0f);

    result->valid = valid != 0;

    return FR_OK;
}

FRESULT storage_save_media(
    const media_result_t *result
)
{
    FIL file;
    char line[256];

    prepare_bus();

    FRESULT status = f_open(
        &file,
        MEDIA_RESULTS_FILE,
        FA_CREATE_ALWAYS | FA_WRITE
    );

    if (status != FR_OK) {
        return status;
    }

    status = write_line(&file, MEDIA_HEADER "\n");

    if (status == FR_OK) {
        snprintf(
            line, sizeof(line),
            "%lu,%lu,%lu,%lu,%lu,%llu,%llu,%llu,%u,%u,%d\n",
            (unsigned long)result->frames_total,
            (unsigned long)result->frames_played,
            (unsigned long)result->frames_dropped,
            (unsigned long)result->frames_late,
            (unsigned long)result->audio_underruns,
            (unsigned long long)result->bytes_read,
            (unsigned long long)result->total_us,
            (unsigned long long)result->sd_read_us,
            (unsigned int)result->stopped,
            (unsigned int)result->valid,
            result->error
        );

        status = write_line(&file, line);
    }

    return close_file(&file, status);
}

FRESULT storage_load_media(
    media_result_t *result
)
{
    FIL file;
    char line[256];

    FRESULT status =
        storage_open_read(&file, MEDIA_RESULTS_FILE);

    if (status != FR_OK) {
        return status;
    }

    status = check_header(&file, MEDIA_HEADER);

    if (status == FR_OK) {
        status = read_line(
            &file, line, sizeof(line)
        );
    }

    unsigned long frames_total = 0;
    unsigned long frames_played = 0;
    unsigned long frames_dropped = 0;
    unsigned long frames_late = 0;
    unsigned long audio_underruns = 0;

    unsigned long long bytes_read = 0;
    unsigned long long total_us = 0;
    unsigned long long sd_read_us = 0;

    unsigned int stopped = 0;
    unsigned int valid = 0;

    int error = 0;

    if (status == FR_OK) {
        int fields = sscanf(
            line,
            "%lu,%lu,%lu,%lu,%lu,%llu,%llu,%llu,%u,%u,%d",
            &frames_total,
            &frames_played,
            &frames_dropped,
            &frames_late,
            &audio_underruns,
            &bytes_read,
            &total_us,
            &sd_read_us,
            &stopped,
            &valid,
            &error
        );

        if (fields != 11 ||
            frames_total == 0 ||
            total_us == 0 ||
            frames_played > frames_total ||
            frames_dropped > frames_total - frames_played ||
            frames_late > frames_played ||
            stopped > 1 ||
            valid > 1 ||
            (valid && (
                stopped ||
                error != 0 ||
                frames_played + frames_dropped != frames_total ||
                bytes_read != (unsigned long long)frames_total * MEDIA_PACKET_BYTES ||
                audio_underruns > (unsigned long long)frames_total * MEDIA_AUDIO_SAMPLES
            ))) {

            status = FR_INT_ERR;
        }
    }

    status = close_file(&file, status);

    if (status != FR_OK) {
        return status;
    }

    media_result_t loaded = {0};

    loaded.frames_total = frames_total;
    loaded.frames_played = frames_played;
    loaded.frames_dropped = frames_dropped;
    loaded.frames_late = frames_late;
    loaded.audio_underruns = audio_underruns;

    loaded.bytes_read = bytes_read;
    loaded.total_us = total_us;
    loaded.sd_read_us = sd_read_us;

    loaded.stopped = stopped != 0;
    loaded.valid = valid != 0;
    loaded.error = error;

    loaded.average_fps =
        (float)frames_played * 1000000.0f /
        total_us;

    if (sd_read_us > 0) {
        loaded.sd_mbps =
            (float)bytes_read / sd_read_us;
    }

    *result = loaded;

    return FR_OK;
}