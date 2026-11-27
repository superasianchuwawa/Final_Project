#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t x;
    uint16_t y;
    bool select;
    bool back;
} joystick_state_t;

void joystick_init(void);

joystick_state_t joystick_read(void);

uint32_t joystick_option(
    uint16_t value,
    uint32_t options
);

#endif