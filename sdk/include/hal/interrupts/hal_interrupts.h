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

#ifdef HAL_EXT_INT_USE_PCMSK_ISR
#  if defined(PCICR) && defined(PCIFR) && defined(PCMSK0)
#    define HAL_HAS_PIN_CHANGE_INTERRUPT

typedef enum
{
#    ifdef PCINT0
  HAL_PCINT0 = 0,
#    endif

#    ifdef PCINT1
  HAL_PCINT1 = 1,
#    endif

#    ifdef PCINT2
  HAL_PCINT2 = 2,
#    endif

#    ifdef PCINT3
  HAL_PCINT3 = 3,
#    endif

#    ifdef PCINT4
  HAL_PCINT4 = 4,
#    endif

#    ifdef PCINT5
  HAL_PCINT5 = 5,
#    endif

#    ifdef PCINT6
  HAL_PCINT6 = 6,
#    endif

#    ifdef PCINT7
  HAL_PCINT7 = 7,
#    endif

#    ifdef PCINT8
  HAL_PCINT8 = 8,
#    endif

#    ifdef PCINT9
  HAL_PCINT9 = 9,
#    endif

#    ifdef PCINT10
  HAL_PCINT10 = 10,
#    endif

#    ifdef PCINT11
  HAL_PCINT11 = 11,
#    endif

#    ifdef PCINT12
  HAL_PCINT12 = 12,
#    endif

#    ifdef PCINT13
  HAL_PCINT13 = 13,
#    endif

#    ifdef PCINT14
  HAL_PCINT14 = 14,
#    endif

#    ifdef PCINT15
  HAL_PCINT15 = 15,
#    endif

#    ifdef PCINT16
  HAL_PCINT16 = 16,
#    endif

#    ifdef PCINT17
  HAL_PCINT17 = 17,
#    endif

#    ifdef PCINT18
  HAL_PCINT18 = 18,
#    endif

#    ifdef PCINT19
  HAL_PCINT19 = 19,
#    endif

#    ifdef PCINT20
  HAL_PCINT20 = 20,
#    endif

#    ifdef PCINT21
  HAL_PCINT21 = 21,
#    endif

#    ifdef PCINT22
  HAL_PCINT22 = 22,
#    endif

#    ifdef PCINT23
  HAL_PCINT23 = 23,
#    endif

#    ifdef PCINT24
  HAL_PCINT24 = 24,
#    endif

#    ifdef PCINT25
  HAL_PCINT25 = 25,
#    endif

#    ifdef PCINT26
  HAL_PCINT26 = 26,
#    endif

#    ifdef PCINT27
  HAL_PCINT27 = 27,
#    endif

#    ifdef PCINT28
  HAL_PCINT28 = 28,
#    endif

#    ifdef PCINT29
  HAL_PCINT29 = 29,
#    endif

#    ifdef PCINT30
  HAL_PCINT30 = 30,
#    endif

#    ifdef PCINT31
  HAL_PCINT31 = 31,
#    endif

  HAL_PCINT_NONE = 0xFF
} pcint_pin_t;

void hal_attach_pin_change_interrupt(pcint_pin_t pcint, interrupt_callback cb);
void hal_detach_pin_change_interrupt(pcint_pin_t pcint);

#    ifdef PCIF0
#      define INTERRUPT_GROUP_0 PCIF0
#    endif

#    ifdef PCIF1
#      define INTERRUPT_GROUP_1 PCIF1
#    endif

#    ifdef PCIF2
#      define INTERRUPT_GROUP_2 PCIF2
#    endif

#    ifdef PCIF3
#      define INTERRUPT_GROUP_3 PCIF3
#    endif

#    define hal_get_pin_change_interrupt_flag(group)   (PCIFR & _BV(group))
#    define hal_clear_pin_change_interrupt_flag(group) (PCIFR = _BV(group))
#  endif
#endif

#endif /* HAL_INTERRUPTS */