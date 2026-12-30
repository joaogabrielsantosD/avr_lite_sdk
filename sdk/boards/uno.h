#ifndef BOARD_UNO_H
#define BOARD_UNO_H

#include <hal/gpio/hal_gpio_pins.h>

#define BOARD_HAS_LED
#define BOARD_LED_PIN   GPIO_PB5
#define BOARD_RESET_PIN GPIO_PC6

#define BOARD_ADC_CHANNELS 6 /* A0..A5 */

#endif /* BOARD_UNO_H */