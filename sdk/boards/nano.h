#ifndef BOARD_NANO_H
#define BOARD_NANO_H

#include <hal/gpio/hal_gpio_pins.h>

#define BOARD_HAS_LED
#define BOARD_LED_PIN   GPIO_PB5
#define BOARD_RESET_PIN GPIO_PC6

#define BOARD_ADC_CHANNELS 8 /* A0..A7 */

#endif /* BOARD_NANO_H */