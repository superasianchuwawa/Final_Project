
#include "power_monitor.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include <stdio.h>

#define CURRENT_GPIO 42
#define VOLTAGE_GPIO 43

#define CURRENT_CHANNEL 2
#define VOLTAGE_CHANNEL 3

#define ADC_REF 3.3f
#define ADC_RESOLUTION 4096.0f

#define SHUNT_RESISTANCE 0.05f
#define AMPLIFIER_GAIN 50.0f
#define DIVIDER_RATIO 2.0f

#define CURRENT_OFFSET 0.0f
#define NUM_SAMPLES 64

static uint64_t start_time;

static float read_adc_average(uint channel)
{
    adc_select_input(channel);
    sleep_us(10);

    adc_read();

    uint32_t sum = 0;

    for (int i = 0; i < NUM_SAMPLES; i++) {
        sum += adc_read();
    }

    return (float)sum / NUM_SAMPLES;
}

void power_monitor_init(void)
{
    adc_init();

    adc_gpio_init(CURRENT_GPIO);
    adc_gpio_init(VOLTAGE_GPIO);

    start_time = time_us_64();
}

power_sample_t power_monitor_read(void)
{
    power_sample_t sample;

    sample.raw_current = read_adc_average(CURRENT_CHANNEL);

    sample.raw_voltage = read_adc_average(VOLTAGE_CHANNEL);

    float adc_i = sample.raw_current * ADC_REF / ADC_RESOLUTION;

    float adc_v = sample.raw_voltage * ADC_REF / ADC_RESOLUTION;

    float current_a = (adc_i - CURRENT_OFFSET) / (AMPLIFIER_GAIN * SHUNT_RESISTANCE);

    sample.supply_voltage_v = adc_v * DIVIDER_RATIO;

    sample.load_voltage_v = sample.supply_voltage_v - current_a * SHUNT_RESISTANCE;

    sample.current_ma = current_a * 1000.0f;

    sample.power_mw = sample.load_voltage_v * sample.current_ma;

    return sample;
}


void power_monitor_print(void)
{
    power_sample_t sample = power_monitor_read();

    double elapsed_s = (time_us_64() - start_time) / 1000000.0;

    printf("----------------------------------------\n");
    printf("         RP2350 POWER MONITOR\n");
    printf("----------------------------------------\n");
    printf("Elapsed Time   : %9.3f s\n", elapsed_s);
    printf("Supply Voltage : %9.3f V\n", sample.supply_voltage_v);
    printf("Load Voltage   : %9.3f V\n", sample.load_voltage_v);
    printf("Current        : %9.3f mA\n", sample.current_ma);
    printf("Power          : %9.3f mW\n", sample.power_mw);
    printf("----------------------------------------\n");
    printf("Current ADC    : %9.2f\n", sample.raw_current);
    printf("Voltage ADC    : %9.2f\n", sample.raw_voltage);
    printf("GP42 Voltage   : %9.4f V\n",
           sample.raw_current * ADC_REF / ADC_RESOLUTION);
    printf("GP43 Voltage   : %9.4f V\n",
           sample.raw_voltage * ADC_REF / ADC_RESOLUTION);
    printf("----------------------------------------\n\n");
}

