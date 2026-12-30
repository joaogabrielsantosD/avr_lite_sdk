#include <assert.h>
#include <avr/interrupt.h>

#include "hal/gpio/hal_interrupts.h"

#if defined(EICRA)
#  define CONTROL_REGA EICRA
#  if defined(EICRB)
#    define CONTROL_REGB EICRB
#  endif
#elif defined(MCUCR)
#  define CONTROL_REGA MCUCR
#else
#  error "Unknown control external interrupt register"
#endif

#if defined(EIMSK)
#  define ENABLE_REG EIMSK
#elif defined(GICR)
#  define ENABLE_REG GICR
#elif defined(GIMSK)
#  define ENABLE_REG GIMSK
#else
#  error "Unknown enable external interrupt register"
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
      CONTROL_REGA = (CONTROL_REGA & ~(_BV(ISC01) | _BV(ISC00))) | (mode << ISC00);
      ENABLE_REG |= _BV(INT0);
      break;
    }
#endif

#ifdef INT1
    case EXT_INT1:
    {
      CONTROL_REGA = (CONTROL_REGA & ~(_BV(ISC11) | _BV(ISC10))) | (mode << ISC10);
      ENABLE_REG |= _BV(INT1);
      break;
    }
#endif

#ifdef INT2
    case EXT_INT2:
    {
      CONTROL_REGA = (CONTROL_REGA & ~(_BV(ISC21) | _BV(ISC20))) | (mode << ISC20);
      ENABLE_REG |= _BV(INT2);
      break;
    }
#endif

#ifdef INT3
    case EXT_INT3:
    {
      CONTROL_REGA = (CONTROL_REGA & ~(_BV(ISC31) | _BV(ISC30))) | (mode << ISC30);
      ENABLE_REG |= _BV(INT3);
      break;
    }
#endif

#ifdef INT4
    case EXT_INT4:
    {
      CONTROL_REGB = (CONTROL_REGB & ~(_BV(ISC41) | _BV(ISC40))) | (mode << ISC40);
      ENABLE_REG |= _BV(INT4);
      break;
    }
#endif

#ifdef INT5
    case EXT_INT5:
    {
      CONTROL_REGB = (CONTROL_REGB & ~(_BV(ISC51) | _BV(ISC50))) | (mode << ISC50);
      ENABLE_REG |= _BV(INT5);
      break;
    }
#endif

#ifdef INT6
    case EXT_INT6:
    {
      CONTROL_REGB = (CONTROL_REGB & ~(_BV(ISC61) | _BV(ISC60))) | (mode << ISC60);
      ENABLE_REG |= _BV(INT6);
      break;
    }
#endif

#ifdef INT7
    case EXT_INT7:
    {
      CONTROL_REGB = (CONTROL_REGB & ~(_BV(ISC71) | _BV(ISC70))) | (mode << ISC70);
      ENABLE_REG |= _BV(INT7);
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
    case EXT_INT0: ENABLE_REG &= ~_BV(INT0); break;
#endif

#ifdef INT1
    case EXT_INT1: ENABLE_REG &= ~_BV(INT1); break;
#endif

#ifdef INT2
    case EXT_INT2: ENABLE_REG &= ~_BV(INT2); break;
#endif

#ifdef INT3
    case EXT_INT3: ENABLE_REG &= ~_BV(INT3); break;
#endif

#ifdef INT4
    case EXT_INT4: ENABLE_REG &= ~_BV(INT4); break;
#endif

#ifdef INT5
    case EXT_INT5: ENABLE_REG &= ~_BV(INT5); break;
#endif

#ifdef INT6
    case EXT_INT6: ENABLE_REG &= ~_BV(INT6); break;
#endif

#ifdef INT7
    case EXT_INT7: ENABLE_REG &= ~_BV(INT7); break;
#endif

    case EXT_INT_NONE:
    default: break;
  }
}

#define EXT_INT_ISR(vect, interrupt)   \
  ISR(vect)                            \
  {                                    \
    if (isr_func[(interrupt)] != NULL) \
    {                                  \
      isr_func[(interrupt)]();         \
    }                                  \
  }

#ifdef INT0
EXT_INT_ISR(INT0_vect, 0)
#endif

#ifdef INT1
EXT_INT_ISR(INT1_vect, 1)
#endif

#ifdef INT2
EXT_INT_ISR(INT2_vect, 2)
#endif

#ifdef INT3
EXT_INT_ISR(INT3_vect, 3)
#endif

#ifdef INT4
EXT_INT_ISR(INT4_vect, 4)
#endif

#ifdef INT5
EXT_INT_ISR(INT5_vect, 5)
#endif

#ifdef INT6
#  ifdef __AVR_ATmega32U4__
EXT_INT_ISR(INT6_vect, 4)
#  else
EXT_INT_ISR(INT6_vect, 6)
#  endif
#endif

#ifdef INT7
EXT_INT_ISR(INT7_vect, 7)
#endif

#ifdef CONFIG_HAL_EXT_INT_USE_FLAGS

#  if defined(EIFR)
#    define HAL_EXT_INT_FLAG_REG EIFR
#  elif defined(GIFR)
#    define HAL_EXT_INT_FLAG_REG GIFR
#  endif

static inline uint8_t hal_ext_int_flag_mask(ext_int_pin_t pin)
{
  switch (pin)
  {
#  ifdef INTF0
    case EXT_INT0: return _BV(INTF0);
#  endif

#  ifdef INTF1
    case EXT_INT1: return _BV(INTF1);
#  endif

#  ifdef INTF2
    case EXT_INT2: return _BV(INTF2);
#  endif

#  ifdef INTF3
    case EXT_INT3: return _BV(INTF3);
#  endif

#  ifdef INTF4
    case EXT_INT4: return _BV(INTF4);
#  endif

#  ifdef INTF5
    case EXT_INT5: return _BV(INTF5);
#  endif

#  ifdef INTF6
    case EXT_INT6: return _BV(INTF6);
#  endif

#  ifdef INTF7
    case EXT_INT7: return _BV(INTF7);
#  endif

    default: return 0;
  }
}

uint8_t hal_get_external_interrupt_flag(ext_int_pin_t pin)
{
  return HAL_EXT_INT_FLAG_REG & hal_ext_int_flag_mask(pin);
}

void hal_clear_external_interrupt_flag(ext_int_pin_t pin)
{
  HAL_EXT_INT_FLAG_REG = hal_ext_int_flag_mask(pin);
}

#endif

#if defined(CONFIG_HAL_EXT_INT_USE_PCMSK_ISR) && defined(HAL_HAS_PIN_CHANGE_INTERRUPT)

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

static uint8_t pin_change_group(uint8_t pcint)
{
#  if defined(__AVR_ATtiny2313A__) || defined(__AVR_ATtiny4313__)
  if (pcint < 8)
  {
    return 0;
  }

  if (pcint < 11)
  {
    return 1;
  }

  return (pcint < 18) ? 2 : 0xFF;
#  else
  return pcint >> 3;
#  endif
}

static uint8_t pin_change_bit(uint8_t pcint)
{
#  if defined(__AVR_ATtiny2313A__) || defined(__AVR_ATtiny4313__)
  if (pcint >= 11)
  {
    return pcint - 11;
  }
#  endif
  return pcint & 0x07;
}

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

static uint8_t pin_change_enable_mask(uint8_t group)
{
  switch (group)
  {
    case 0: return _BV(PCIE0);

#  ifdef PCIE1
    case 1: return _BV(PCIE1);
#  endif

#  ifdef PCIE2
    case 2: return _BV(PCIE2);
#  endif

#  ifdef PCIE3
    case 3: return _BV(PCIE3);
#  endif

    default: return 0;
  }
}

#  ifdef CONFIG_HAL_EXT_INT_USE_FLAGS
static uint8_t pin_change_flag_mask(pcint_group_t group)
{
  switch (group)
  {
    case HAL_PCINT_GROUP_0: return _BV(PCIF0);

#    ifdef PCIF1
    case HAL_PCINT_GROUP_1: return _BV(PCIF1);
#    endif

#    ifdef PCIF2
    case HAL_PCINT_GROUP_2: return _BV(PCIF2);
#    endif

#    ifdef PCIF3
    case HAL_PCINT_GROUP_3: return _BV(PCIF3);
#    endif

    default: return 0;
  }
}

uint8_t hal_get_pin_change_interrupt_flag(pcint_group_t group)
{
  return HAL_PCINT_FLAG_REG & pin_change_flag_mask(group);
}

void hal_clear_pin_change_interrupt_flag(pcint_group_t group)
{
  HAL_PCINT_FLAG_REG = pin_change_flag_mask(group);
}
#  endif

void hal_attach_pin_change_interrupt(pcint_pin_t pcint, interrupt_callback cb)
{
  uint8_t group = pin_change_group((uint8_t) pcint);
  volatile uint8_t *mask = pin_change_mask_register(group);

  if (mask == NULL)
  {
    return;
  }

  uint8_t oldsreg = SREG;
  cli();

  pc_isr_func[group] = cb;
  *mask |= _BV(pin_change_bit((uint8_t) pcint));
  HAL_PCINT_CTRL_REG |= pin_change_enable_mask(group);

  SREG = oldsreg;
}

void hal_detach_pin_change_interrupt(pcint_pin_t pcint)
{
  uint8_t group = pin_change_group((uint8_t) pcint);
  volatile uint8_t *mask = pin_change_mask_register(group);

  if (mask == NULL)
  {
    return;
  }

  uint8_t oldsreg = SREG;
  cli();

  *mask &= ~_BV(pin_change_bit((uint8_t) pcint));

  if (*mask == 0)
  {
    HAL_PCINT_CTRL_REG &= ~pin_change_enable_mask(group);
    pc_isr_func[group] = NULL;
  }

  SREG = oldsreg;
}

#  define PIN_CHANGE_ISR(vect, group)   \
    ISR(vect)                           \
    {                                   \
      if (pc_isr_func[(group)] != NULL) \
      {                                 \
        pc_isr_func[(group)]();         \
      }                                 \
    }

#  if defined(PCINT0_vect)
PIN_CHANGE_ISR(PCINT0_vect, 0)
#  elif defined(PCINT_vect)
PIN_CHANGE_ISR(PCINT_vect, 0)
#  endif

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