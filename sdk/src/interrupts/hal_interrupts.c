#include <assert.h>
#include <avr/interrupt.h>

#include "hal/interrupts/hal_interrupts.h"

#if !defined(EICRA) || !defined(EIMSK)
#  error "error about External Interrupt registers. Unknown chip"
#endif

#if defined(ISC71) && defined(ISC70)
#  define EXTERNAL_INTERRUPT_COUNT 8
#elif defined(ISC61) && defined(ISC60) && !defined(__AVR_ATmega32U4__)
#  define EXTERNAL_INTERRUPT_COUNT 7
#elif defined(ISC61) && defined(ISC60) && defined(__AVR_ATmega32U4__)
#  define EXTERNAL_INTERRUPT_COUNT 5
#elif defined(ISC51) && defined(ISC50)
#  define EXTERNAL_INTERRUPT_COUNT 6
#elif defined(ISC41) && defined(ISC40)
#  define EXTERNAL_INTERRUPT_COUNT 5
#elif defined(ISC31) && defined(ISC30)
#  define EXTERNAL_INTERRUPT_COUNT 4
#elif defined(ISC21) && defined(ISC20)
#  define EXTERNAL_INTERRUPT_COUNT 3
#elif defined(ISC11) && defined(ISC10)
#  define EXTERNAL_INTERRUPT_COUNT 2
#elif defined(ISC01) && defined(ISC00)
#  define EXTERNAL_INTERRUPT_COUNT 1
#else
#  error "Dont have any external interrupt"
#endif

static volatile interrupt_callback isr_func[EXTERNAL_INTERRUPT_COUNT];

void hal_attach_interrupt(ext_int_pin_t pin, ext_int_mode_t mode, interrupt_callback cb)
{
#ifdef __AVR_ATmega32U4__
  assert((pin == EXT_INT6) || (pin <= INT3));
#else
  assert((pin < EXTERNAL_INTERRUPT_COUNT) && (pin != EXT_INT_NONE));
#endif

#ifdef __AVR_ATmega32U4__
  isr_func[(pin == EXT_INT6) ? 4 : pin] = cb;
#else
  isr_func[pin] = cb;
#endif

  switch (pin)
  {
#ifdef INT0
    case EXT_INT0:
    {
      EICRA = (EICRA & ~(_BV(ISC01) | _BV(ISC00))) | (mode << ISC00);
      EIMSK |= _BV(INT0);
      break;
    }
#endif

#ifdef INT1
    case EXT_INT1:
    {
      EICRA = (EICRA & ~(_BV(ISC11) | _BV(ISC10))) | (mode << ISC10);
      EIMSK |= _BV(INT1);
      break;
    }
#endif

#ifdef INT2
    case EXT_INT2:
    {
      EICRA = (EICRA & ~(_BV(ISC21) | _BV(ISC20))) | (mode << ISC20);
      EIMSK |= _BV(INT2);
      break;
    }
#endif

#ifdef INT3
    case EXT_INT3:
    {
      EICRA = (EICRA & ~(_BV(ISC31) | _BV(ISC30))) | (mode << ISC30);
      EIMSK |= _BV(INT3);
      break;
    }
#endif

#ifdef INT4
    case EXT_INT4:
    {
      EICRB = (EICRB & ~(_BV(ISC41) | _BV(ISC40))) | (mode << ISC40);
      EIMSK |= _BV(INT4);
      break;
    }
#endif

#ifdef INT5
    case EXT_INT5:
    {
      EICRB = (EICRB & ~(_BV(ISC51) | _BV(ISC50))) | (mode << ISC50);
      EIMSK |= _BV(INT5);
      break;
    }
#endif

#ifdef INT6
    case EXT_INT6:
    {
      EICRB = (EICRB & ~(_BV(ISC61) | _BV(ISC60))) | (mode << ISC60);
      EIMSK |= _BV(INT6);
      break;
    }
#endif

#ifdef INT7
    case EXT_INT7:
    {
      EICRB = (EICRB & ~(_BV(ISC71) | _BV(ISC70))) | (mode << ISC70);
      EIMSK |= _BV(INT7);
      break;
    }
#endif

    case EXT_INT_NONE:
    default: return;
  }
}

void hal_detach_interrupt(ext_int_pin_t pin)
{
#ifdef __AVR_ATmega32U4__
  assert((pin == EXT_INT6) || (pin <= INT3));
#else
  assert((pin < EXTERNAL_INTERRUPT_COUNT) && (pin != EXT_INT_NONE));
#endif

#ifdef __AVR_ATmega32U4__
  isr_func[(pin == EXT_INT6) ? 4 : pin] = NULL;
#else
  isr_func[pin] = NULL;
#endif

  switch (pin)
  {
#ifdef INT0
    case EXT_INT0: EIMSK &= ~_BV(INT0); break;
#endif

#ifdef INT1
    case EXT_INT1: EIMSK &= ~_BV(INT1); break;
#endif

#ifdef INT2
    case EXT_INT2: EIMSK &= ~_BV(INT2); break;
#endif

#ifdef INT3
    case EXT_INT3: EIMSK &= ~_BV(INT3); break;
#endif

#ifdef INT4
    case EXT_INT4: EIMSK &= ~_BV(INT4); break;
#endif

#ifdef INT5
    case EXT_INT5: EIMSK &= ~_BV(INT5); break;
#endif

#ifdef INT6
    case EXT_INT6: EIMSK &= ~_BV(INT6); break;
#endif

#ifdef INT7
    case EXT_INT7: EIMSK &= ~_BV(INT7); break;
#endif

    case EXT_INT_NONE:
    default: break;
  }
}

#define EXT_INT_ISR(vect, interrupt)   \
  ISR((vect))                          \
  {                                    \
    if (isr_func[(interrupt)] != NULL) \
    {                                  \
      isr_func[(interrupt)]();         \
    }                                  \
  }

#ifdef INT0
EXT_INT_ISR(INT0_vect, 0);
#endif

#ifdef INT1
EXT_INT_ISR(INT1_vect, 1);
#endif

#ifdef INT2
EXT_INT_ISR(INT2_vect, 2);
#endif

#ifdef INT3
EXT_INT_ISR(INT3_vect, 3);
#endif

#ifdef INT4
EXT_INT_ISR(INT4_vect, 4);
#endif

#ifdef INT5
EXT_INT_ISR(INT5_vect, 5);
#endif

#ifdef INT6
#  ifdef __AVR_ATmega32U4__
EXT_INT_ISR(INT6_vect, 4);
#  else
EXT_INT_ISR(INT6_vect, 6);
#  endif
#endif

#ifdef INT7
EXT_INT_ISR(INT7_vect, 7);
#endif

#if defined(HAL_EXT_INT_USE_PCMSK_ISR) && defined(HAL_HAS_PIN_CHANGE_INTERRUPT)

#  if defined(PCMSK3)
#    define PIN_CHANGE_GROUP_COUNT 4
#  elif defined(PCMSK2)
#    define PIN_CHANGE_GROUP_COUNT 3
#  elif defined(PCMSK1)
#    define PIN_CHANGE_GROUP_COUNT 2
#  else
#    define PIN_CHANGE_GROUP_COUNT 1
#  endif

static volatile interrupt_callback pc_isr_func[PIN_CHANGE_GROUP_COUNT];

static volatile uint8_t *pin_change_mask_register(uint8_t group)
{
  switch (group)
  {
    case 0: return &PCMSK0;
#  ifdef PCMSK1
    case 1: return &PCMSK1;
#  endif
#  ifdef PCMSK2
    case 2: return &PCMSK2;
#  endif
#  ifdef PCMSK3
    case 3: return &PCMSK3;
#  endif
    default: return NULL;
  }
}

void hal_attach_pin_change_interrupt(pcint_pin_t pcint, interrupt_callback cb)
{
  uint8_t group = pcint / 8;
  volatile uint8_t *mask = pin_change_mask_register(group);

  assert(mask != NULL);

  pc_isr_func[group] = cb;
  *mask |= _BV(pcint % 8);

  if (!(PCICR & _BV(group)))
  {
    hal_clear_pin_change_interrupt_flag(group);
    PCICR |= _BV(group);
  }
}

void hal_detach_pin_change_interrupt(pcint_pin_t pcint)
{
  uint8_t group = pcint / 8;
  volatile uint8_t *mask = pin_change_mask_register(group);

  assert(mask != NULL);

  *mask &= ~_BV(pcint % 8);

  if (*mask == 0)
  {
    PCICR &= ~_BV(group);
    pc_isr_func[group] = NULL;
  }
}

#  define PIN_CHANGE_ISR(vect, group)   \
    ISR(vect)                           \
    {                                   \
      if (pc_isr_func[(group)] != NULL) \
      {                                 \
        pc_isr_func[(group)]();         \
      }                                 \
    }

PIN_CHANGE_ISR(PCINT0_vect, 0)

#  ifdef PCMSK1
PIN_CHANGE_ISR(PCINT1_vect, 1)
#  endif

#  ifdef PCMSK2
PIN_CHANGE_ISR(PCINT2_vect, 2)
#  endif

#  ifdef PCMSK3
PIN_CHANGE_ISR(PCINT3_vect, 3)
#  endif

#endif