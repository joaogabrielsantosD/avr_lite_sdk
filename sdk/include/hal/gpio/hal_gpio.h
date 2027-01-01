#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "hal/chip.h"
#include <avr/interrupt.h>
#include <stdint.h>

#if defined(MCUCR) && defined(PUD)
#  define DISABLE_ALL_PULL_UPs (MCUCR |= _BV(PUD))
#else
#  define DISABLE_ALL_PULL_UPs ((void) 0)
#endif

#if defined(MCUCR) && defined(PUD)
#  define ENABLE_PULL_UPs (MCUCR &= ~_BV(PUD))
#else
#  define ENABLE_PULL_UPs ((void) 0)
#endif

typedef struct
{
  volatile uint8_t *pin, *ddr, *port;
  uint8_t mask;
} hal_gpio_t;

#define GPIO_MASK(p, m) ((hal_gpio_t) {&PIN##p, &DDR##p, &PORT##p, (m)})
#define GPIO(p, bit)    GPIO_MASK(p, _BV(bit))

#define GPIO_INLINE static inline __attribute__((always_inline))

GPIO_INLINE void hal_gpio_reg_write(volatile uint8_t *reg, uint8_t mask, uint8_t value)
{
  if (value)
  {
    *reg |= mask;
  }

  else
  {
    *reg &= ~mask;
  }
}

GPIO_INLINE void hal_gpio_write(hal_gpio_t io, uint8_t value)
{
  uint8_t oldsreg = SREG;
  cli();
  hal_gpio_reg_write(io.port, io.mask, value);
  SREG = oldsreg;
}

GPIO_INLINE uint8_t hal_gpio_read(hal_gpio_t io)
{
  return (*io.pin & io.mask) != 0;
}

GPIO_INLINE uint8_t hal_gpio_read_all(hal_gpio_t io)
{
  return (*io.pin & io.mask) == io.mask;
}

GPIO_INLINE void hal_gpio_toggle(hal_gpio_t io)
{
  *io.port ^= io.mask;
}

GPIO_INLINE void hal_gpio_input(hal_gpio_t io, uint8_t pullup)
{
  uint8_t oldsreg = SREG;
  cli();
  hal_gpio_reg_write(io.ddr, io.mask, 0);
  hal_gpio_reg_write(io.port, io.mask, pullup);
  SREG = oldsreg;
}

GPIO_INLINE void hal_gpio_output(hal_gpio_t io, uint8_t initial_value)
{
  uint8_t oldsreg = SREG;
  cli();
  hal_gpio_write(io, initial_value);
  hal_gpio_reg_write(io.ddr, io.mask, 1);
  SREG = oldsreg;
}

typedef enum __attribute__((packed))
{
  HAL_GPIO_INPUT,
  HAL_GPIO_INPUT_PULLUP,
  HAL_GPIO_OUTPUT_LOW,
  HAL_GPIO_OUTPUT_HIGH,
} hal_gpio_mode_t;

GPIO_INLINE void hal_gpio_set_mode(hal_gpio_t io, hal_gpio_mode_t mode)
{
  switch (mode)
  {
    case HAL_GPIO_INPUT: hal_gpio_input(io, 0); break;
    case HAL_GPIO_INPUT_PULLUP: hal_gpio_input(io, 1); break;
    case HAL_GPIO_OUTPUT_LOW: hal_gpio_output(io, 0); break;
    case HAL_GPIO_OUTPUT_HIGH: hal_gpio_output(io, 1); break;
  }
}

#endif /* HAL_GPIO_H */