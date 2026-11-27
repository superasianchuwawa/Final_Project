#include "joystick.h"
#include "config.h"

#include "pico/stdlib.h"
#include "hardware/adc.h"

static bool previous_select;
static bool previous_back;

void joystick_init(void)
{
    adc_init();

    adc_gpio_init(JOYSTICK_X_PIN);
    adc_gpio_init(JOYSTICK_Y_PIN);

    gpio_init(SELECT_BUTTON_PIN);
    gpio_set_dir(SELECT_BUTTON_PIN, GPIO_IN);

    gpio_init(BACK_BUTTON_PIN);
    gpio_set_dir(BACK_BUTTON_PIN, GPIO_IN);

    previous_select = gpio_get(SELECT_BUTTON_PIN);
    previous_back = gpio_get(BACK_BUTTON_PIN);
}

static uint16_t read_axis(uint32_t channel)
{
    adc_select_input(channel);

    adc_read();

    uint32_t sum = 0;

    for (int i = 0; i < 8; i++) {
        sum += adc_read();
    }

    return sum / 8u;
}

joystick_state_t joystick_read(void)
{
    joystick_state_t state;

    state.x = read_axis(JOYSTICK_X_CHANNEL);
    state.y = read_axis(JOYSTICK_Y_CHANNEL);

    bool select = gpio_get(SELECT_BUTTON_PIN);
    bool back = gpio_get(BACK_BUTTON_PIN);

    state.select = select && !previous_select;
    state.back = back && !previous_back;

    previous_select = select;
    previous_back = back;

    return state;
}

uint32_t joystick_option(
    uint16_t value,
    uint32_t options
)
{
    if (options == 0) {
        return 0;
    }

    return (uint32_t)value * options / 4096u;
}