#ifndef POWER_MONITOR_H
#define POWER_MONITOR_H

#include <stdint.h>

typedef struct {
    float raw_current;
    float raw_voltage;
    float supply_voltage_v;
    float load_voltage_v;
    float current_ma;
    float power_mw;
} power_sample_t;

void power_monitor_init(void);

power_sample_t power_monitor_read(void);

void power_monitor_print(void);

#endif
