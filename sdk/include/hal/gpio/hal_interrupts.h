#ifndef HAL_INTERRUPTS_H
#define HAL_INTERRUPTS_H

#include "hal/chip.h"
#include <stdint.h>

typedef enum __attribute__((packed))
{
#ifdef INT0
  EXT_INT0 = 0,
#endif

#ifdef INT1
  EXT_INT1 = 1,
#endif

#ifdef INT2
  EXT_INT2 = 2,
#endif

#ifdef INT3
  EXT_INT3 = 3,
#endif

#ifdef INT4
  EXT_INT4 = 4,
#endif

#ifdef INT5
  EXT_INT5 = 5,
#endif

#ifdef INT6
  EXT_INT6 = 6,
#endif

#ifdef INT7
  EXT_INT7 = 7,
#endif

  EXT_INT_NONE = 0xFF
} ext_int_pin_t;

typedef enum __attribute__((packed))
{
  EXT_INT_LOW_LEVEL = 0x00,
  EXT_INT_CHANGE = 0x01,
  EXT_INT_FALLING = 0x02,
  EXT_INT_RISING = 0x03,
} ext_int_mode_t;

typedef void (*interrupt_callback)(void);

void hal_attach_interrupt(ext_int_pin_t pin, ext_int_mode_t mode, interrupt_callback cb);
void hal_detach_interrupt(ext_int_pin_t pin);

#ifdef CONFIG_HAL_EXT_INT_USE_FLAGS
uint8_t hal_get_external_interrupt_flag(ext_int_pin_t pin);
void hal_clear_external_interrupt_flag(ext_int_pin_t pin);
#else
#  define hal_get_external_interrupt_flag(ext_pin)   ((void) (ext_pin), 0)
#  define hal_clear_external_interrupt_flag(ext_pin) ((void) (ext_pin))
#endif

#ifdef CONFIG_HAL_EXT_INT_USE_PCMSK_ISR

#  if !defined(PCMSK0) && defined(PCMSK)
#    define PCMSK0 PCMSK
#  endif
#  if !defined(PCIE0) && defined(PCIE)
#    define PCIE0 PCIE
#  endif
#  if !defined(PCIF0) && defined(PCIF)
#    define PCIF0 PCIF
#  endif

#  if defined(PCICR)
#    define HAL_PCINT_CTRL_REG PCICR
#  elif defined(GIMSK)
#    define HAL_PCINT_CTRL_REG GIMSK
#  elif defined(GICR)
#    define HAL_PCINT_CTRL_REG GICR
#  elif defined(EIMSK)
#    define HAL_PCINT_CTRL_REG EIMSK
#  endif

#  if defined(PCIFR)
#    define HAL_PCINT_FLAG_REG PCIFR
#  elif defined(GIFR)
#    define HAL_PCINT_FLAG_REG GIFR
#  elif defined(EIFR)
#    define HAL_PCINT_FLAG_REG EIFR
#  endif

#  if defined(PCMSK0) && defined(PCIE0) && defined(HAL_PCINT_CTRL_REG)
#    define HAL_HAS_PIN_CHANGE_INTERRUPT

typedef enum __attribute__((packed))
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

typedef enum __attribute__((packed))
{
  HAL_PCINT_GROUP_0 = 0,

#    ifdef PCMSK1
  HAL_PCINT_GROUP_1 = 1,
#    endif

#    ifdef PCMSK2
  HAL_PCINT_GROUP_2 = 2,
#    endif

#    ifdef PCMSK3
  HAL_PCINT_GROUP_3 = 3,
#    endif

  HAL_PCINT_GROUP_NONE = 0xFF
} pcint_group_t;

void hal_attach_pin_change_interrupt(pcint_pin_t pcint, interrupt_callback cb);
void hal_detach_pin_change_interrupt(pcint_pin_t pcint);

#    ifdef CONFIG_HAL_EXT_INT_USE_FLAGS
uint8_t hal_get_pin_change_interrupt_flag(pcint_group_t group);
void hal_clear_pin_change_interrupt_flag(pcint_group_t group);
#    else
#      define hal_get_pin_change_interrupt_flag(group)   ((void) (group), 0)
#      define hal_clear_pin_change_interrupt_flag(group) ((void) (group))
#    endif

#  endif /* PCMSK0 && PCIE0 */
#endif   /* CONFIG_HAL_EXT_INT_USE_PCMSK_ISR */

#endif /* HAL_EXT_INT_H */