#ifndef HAL_INTERRUPTS
#define HAL_INTERRUPTS

#include "hal/chip.h"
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

typedef enum
{
#ifdef INT0
  EXT_INT0 = INT0,
#endif

#ifdef INT1
  EXT_INT1 = INT1,
#endif

#ifdef INT2
  EXT_INT2 = INT2,
#endif

#ifdef INT3
  EXT_INT3 = INT3,
#endif

#ifdef INT4
  EXT_INT4 = INT4,
#endif

#ifdef INT5
  EXT_INT5 = INT5,
#endif

#ifdef INT6
  EXT_INT6 = INT6,
#endif

#ifdef INT7
  EXT_INT7 = INT7,
#endif

  EXT_INT_NONE = 0xFF
} ext_int_pin_t;

typedef enum
{
  EXT_INT_LOW_LEVEL = 0x00,
  EXT_INT_CHANGE = 0x01,
  EXT_INT_FALLING = 0x02,
  EXT_INT_RISING = 0x03,
} ext_int_mode_t;

typedef void (*interrupt_callback)(void);

void hal_attach_interrupt(ext_int_pin_t pin, ext_int_mode_t mode, interrupt_callback cb);
void hal_detach_interrupt(ext_int_pin_t pin);

#ifdef EIFR
#  define hal_get_external_interrupt_flag(ext_pin)   ((EIFR & _BV((ext_int_pin_t) (ext_pin))))
#  define hal_clear_external_interrupt_flag(ext_pin) ((EIFR = _BV((ext_int_pin_t) (ext_pin))))
#endif

#endif /* HAL_INTERRUPTS */