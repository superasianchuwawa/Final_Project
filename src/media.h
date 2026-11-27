#ifndef MEDIA_H
#define MEDIA_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t frames_total;
    uint32_t frames_played;
    uint32_t frames_dropped;
    uint32_t frames_late;

    uint32_t audio_underruns;

    uint64_t bytes_read;
    uint64_t total_us;
    uint64_t sd_read_us;

    float average_fps;
    float sd_mbps;

    bool stopped;
    bool valid;

    int error;
} media_result_t;

media_result_t media_run(void);

#endif