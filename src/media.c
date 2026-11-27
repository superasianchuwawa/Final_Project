#include "media.h"
#include "config.h"
#include "storage.h"
#include "tft.h"
#include "joystick.h"

#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"

#define SAMPLE_US (1000000u / MEDIA_AUDIO_RATE)
#define FRAME_US  (1000000u / MEDIA_FPS)

_Static_assert(MEDIA_AUDIO_RATE % MEDIA_FPS == 0,
               "Audio samples per frame must be integral");
_Static_assert(1000000u % MEDIA_AUDIO_RATE == 0,
               "Audio period must be an integer number of microseconds");
_Static_assert(1000000u % MEDIA_FPS == 0,
               "Frame period must be an integer number of microseconds");
_Static_assert(MEDIA_WIDTH <= TFT_WIDTH && MEDIA_HEIGHT <= TFT_HEIGHT,
               "Media frame must fit the display");

static uint8_t frame_buffer[MEDIA_FRAME_BYTES];
static uint8_t audio_buffer[2][MEDIA_AUDIO_SAMPLES];
static volatile uint32_t ready_frame[2];
static volatile uint32_t next_sample;
static volatile uint32_t underrun_samples;
static uint32_t total_samples;
static uint64_t playback_start_us;
static repeating_timer_t audio_timer;

static void audio_init(void)
{
    gpio_set_function(AUDIO_PWM_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(AUDIO_PWM_PIN);
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_wrap(&cfg, 255);
    pwm_config_set_clkdiv(&cfg, 10.0f);
    pwm_init(slice, &cfg, false);
    pwm_set_gpio_level(AUDIO_PWM_PIN, 128);
    pwm_set_enabled(slice, true);
}

static void audio_stop(void)
{
    pwm_set_gpio_level(AUDIO_PWM_PIN, 0);
    pwm_set_enabled(pwm_gpio_to_slice_num(AUDIO_PWM_PIN), false);
    gpio_init(AUDIO_PWM_PIN);
    gpio_put(AUDIO_PWM_PIN, 0);
    gpio_set_dir(AUDIO_PWM_PIN, GPIO_OUT);
}

static void audio_service(uint64_t now)
{
    uint64_t due = (now - playback_start_us) / SAMPLE_US;
    uint32_t sample = next_sample;

    if (due >= total_samples) {
        underrun_samples += total_samples - sample;
        next_sample = total_samples;
        pwm_set_gpio_level(AUDIO_PWM_PIN, 128);
        return;
    }

    if (due < sample) {
        return;
    }

    /* Skip expired samples instead of replaying them in a burst. */
    underrun_samples += (uint32_t)due - sample;
    sample = (uint32_t)due;

    uint32_t frame = sample / MEDIA_AUDIO_SAMPLES;
    uint32_t offset = sample % MEDIA_AUDIO_SAMPLES;
    uint32_t slot = frame % 2u;
    uint8_t value = 128;

    if (ready_frame[slot] == frame) {
        value = audio_buffer[slot][offset];
    } else {
        underrun_samples++;
    }

    pwm_set_gpio_level(AUDIO_PWM_PIN, value);
    next_sample = sample + 1u;
}

static bool audio_callback(repeating_timer_t *timer)
{
    (void)timer;
    audio_service(time_us_64());
    return true;
}

static bool stop_requested(void)
{
    joystick_state_t input = joystick_read();
    int key = getchar_timeout_us(0);
    return input.back || key == 'b' || key == 'B';
}

static FRESULT read_exact(FIL *file, void *buffer, UINT length,
                          media_result_t *result)
{
    UINT count = 0;
    uint64_t start = time_us_64();
    FRESULT status = f_read(file, buffer, length, &count);
    result->sd_read_us += time_us_64() - start;
    result->bytes_read += count;

    if (status != FR_OK) {
        return status;
    }
    return count == length ? FR_OK : FR_DISK_ERR;
}

static FRESULT read_packet(FIL *file, uint32_t frame,
                           media_result_t *result)
{
    uint32_t slot = frame % 2u;

    /* The timer must not read a slot while FatFs is overwriting it. */
    uint32_t irq = save_and_disable_interrupts();
    ready_frame[slot] = UINT32_MAX;
    restore_interrupts(irq);

    FRESULT status = read_exact(file, audio_buffer[slot],
                                MEDIA_AUDIO_SAMPLES, result);
    if (status != FR_OK) {
        return status;
    }

    irq = save_and_disable_interrupts();
    ready_frame[slot] = frame;
    restore_interrupts(irq);

    /* Publish audio before reading the larger video payload. */
    return read_exact(file, frame_buffer, MEDIA_FRAME_BYTES, result);
}

static bool wait_until_us(uint64_t deadline)
{
    while (time_us_64() < deadline) {
        if (stop_requested()) {
            return false;
        }
        sleep_ms(1);
    }
    return !stop_requested();
}

media_result_t media_run(void)
{
    media_result_t result = {0};
    FIL file;
    FRESULT status = storage_open_read(&file, MEDIA_FILE);
    if (status != FR_OK) {
        result.error = status;
        return result;
    }

    uint64_t file_size = f_size(&file);
    if (file_size == 0 || file_size % MEDIA_PACKET_BYTES != 0 ||
        file_size / MEDIA_PACKET_BYTES > UINT32_MAX / MEDIA_AUDIO_SAMPLES) {
        result.error = -1;
        f_close(&file);
        return result;
    }

    result.frames_total = (uint32_t)(file_size / MEDIA_PACKET_BYTES);
    total_samples = result.frames_total * MEDIA_AUDIO_SAMPLES;
    next_sample = 0;
    underrun_samples = 0;
    ready_frame[0] = UINT32_MAX;
    ready_frame[1] = UINT32_MAX;

    /* Startup prefetch is included in SD statistics, not playback time. */
    status = read_packet(&file, 0, &result);
    if (status != FR_OK) {
        result.error = status;
        f_close(&file);
        return result;
    }

    tft_clear(&tft2, TFT_BLACK);
    audio_init();
    playback_start_us = time_us_64();
    audio_service(playback_start_us);

    if (!add_repeating_timer_us(-(int64_t)SAMPLE_US,
                                audio_callback, NULL, &audio_timer)) {
        result.error = -2;
        audio_stop();
        f_close(&file);
        return result;
    }

    for (uint32_t frame = 0; frame < result.frames_total; frame++) {
        if (stop_requested()) {
            result.stopped = true;
            break;
        }

        if (frame != 0) {
            status = read_packet(&file, frame, &result);
            if (status != FR_OK) {
                result.error = status;
                break;
            }
        }

        uint64_t frame_start = playback_start_us + (uint64_t)frame * FRAME_US;
        uint64_t frame_end = frame_start + FRAME_US;

        if (!wait_until_us(frame_start)) {
            result.stopped = true;
            break;
        }

        if (time_us_64() >= frame_end) {
            result.frames_dropped++;
            continue;
        }

        tft_draw_image(&tft2,
                       (TFT_WIDTH - MEDIA_WIDTH) / 2,
                       (TFT_HEIGHT - MEDIA_HEIGHT) / 2,
                       MEDIA_WIDTH, MEDIA_HEIGHT, frame_buffer);

        result.frames_played++;
        if (time_us_64() > frame_end) {
            result.frames_late++;
        }
    }

    if (!result.stopped && result.error == 0) {
        uint64_t end = playback_start_us + (uint64_t)result.frames_total * FRAME_US;
        if (!wait_until_us(end)) {
            result.stopped = true;
        }
    }

    result.total_us = time_us_64() - playback_start_us;
    cancel_repeating_timer(&audio_timer);

    /* Count final missed sample slots even if the timer was delayed. */
    uint64_t due = result.total_us / SAMPLE_US;
    if (due > total_samples) {
        due = total_samples;
    }
    if (due > next_sample) {
        underrun_samples += (uint32_t)due - next_sample;
    }
    result.audio_underruns = underrun_samples;
    audio_stop();

    status = f_close(&file);
    if (result.error == 0 && status != FR_OK) {
        result.error = status;
    }

    if (result.total_us > 0) {
        result.average_fps = (float)result.frames_played * 1000000.0f /
                             result.total_us;
    }
    if (result.sd_read_us > 0) {
        result.sd_mbps = (float)result.bytes_read / result.sd_read_us;
    }

    /* A valid run completed; playback quality is reported separately. */
    result.valid = !result.stopped && result.error == 0 &&
                   result.frames_played + result.frames_dropped == result.frames_total;
    return result;
}
