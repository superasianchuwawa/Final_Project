#ifndef CONFIG_H
#define CONFIG_H

#define MAX_SIZE_KIB             64u
#define MAX_WORDS                (MAX_SIZE_KIB * 1024u / 4u)

#define XIP_CACHE_SIZE_KIB        16u

#define BENCHMARK_SIZE_COUNT      5u
#define BENCHMARK_SIZES_KIB       {4u, 8u, 16u, 32u, 64u}

#define BENCHMARK_TRIALS          10u
#define BENCHMARK_CHECKSUM        100u

#define TFT_WIDTH                 240u
#define TFT_HEIGHT                320u

#define SPI_MISO_PIN              16u
#define SPI_MOSI_PIN              19u
#define SPI_SCK_PIN               18u

#define TFT_CS_PIN                17u
#define TFT_RESET_PIN             14u
#define TFT_DC_PIN                15u

#define TFT2_CS_PIN               27u
#define TFT2_DC_PIN               28u
#define TFT2_RESET_PIN            29u

#define SD_CS_PIN                 20u

#define TFT_SPI_BAUDRATE          10000000u

#define JOYSTICK_X_PIN            40u
#define JOYSTICK_Y_PIN            41u

#define JOYSTICK_X_CHANNEL        0u
#define JOYSTICK_Y_CHANNEL        1u

#define SELECT_BUTTON_PIN         21u
#define BACK_BUTTON_PIN           26u

#define AUDIO_PWM_PIN             30u

#define MEDIA_WIDTH               160u
#define MEDIA_HEIGHT              120u
#define MEDIA_FPS                 10u
#define MEDIA_AUDIO_RATE          8000u

#define MEDIA_FRAME_BYTES         (MEDIA_WIDTH * MEDIA_HEIGHT * 2u)
#define MEDIA_AUDIO_SAMPLES       (MEDIA_AUDIO_RATE / MEDIA_FPS)
#define MEDIA_PACKET_BYTES        (MEDIA_FRAME_BYTES + MEDIA_AUDIO_SAMPLES)

#define MEDIA_FILE                "0:/MEDIA.BIN"

#endif