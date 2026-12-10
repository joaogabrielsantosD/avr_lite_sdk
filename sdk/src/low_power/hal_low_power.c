#include "hal/low_power/hal_low_power.h"

#include <avr/interrupt.h>

#if HAL_LP_HAS_TIMED_WAKEUP

#  ifdef WDTCSR
#    define LP_WDT_REG WDTCSR
#  else
#    define LP_WDT_REG WDTCR
#  endif

#  ifdef WDIE
#    define LP_WDT_IE _BV(WDIE)
#  else
#    define LP_WDT_IE _BV(WDTIE)
#  endif

/* Writing 1 clears a stale interrupt flag. */
#  if defined(WDIF)
#    define LP_WDT_IF _BV(WDIF)
#  elif defined(WDTIF)
#    define LP_WDT_IF _BV(WDTIF)
#  else
#    define LP_WDT_IF 0
#  endif

#  if !defined(WDT_vect) && defined(WDT_OVERFLOW_vect)
#    define WDT_vect WDT_OVERFLOW_vect
#  endif

static volatile uint8_t wdt_expired;

ISR(WDT_vect)
{
  wdt_disable();
  wdt_expired = 1;
}

static void wdt_start_interrupt(uint8_t period)
{
  uint8_t cfg = LP_WDT_IF | LP_WDT_IE | (period & 0x07);

#  ifdef WDP3
  if (period & 0x08)
  {
    cfg |= _BV(WDP3);
  }
#  endif

  wdt_reset();
  MCUSR &= ~_BV(WDRF);

  __asm__ __volatile__("sts %0, %1"
                       "\n\t"
                       "sts %0, %2"
                       :
                       : "n"(_SFR_MEM_ADDR(LP_WDT_REG)), "r"((uint8_t) (_BV(WDCE) | _BV(WDE))), "r"(cfg)
                       : "memory");
}

#endif

static void enter_sleep(lp_mode_t mode, lp_bod_t bod)
{
  set_sleep_mode(mode);
  sleep_enable();

#ifdef sleep_bod_disable
  if (bod == LP_BOD_OFF)
  {
    sleep_bod_disable();
  }
#else
  (void) bod;
#endif

  sei();
  sleep_cpu();
  sleep_disable();
}

uint8_t hal_sleep_enter(lp_mode_t mode, lp_period_t period, lp_bod_t bod)
{
  uint8_t sreg = SREG;
  uint8_t expired = 0;
  cli();

#if !HAL_LP_HAS_TIMED_WAKEUP
  /* No timed wake-up here: return at once instead of sleeping forever. */
  if (period != LP_SLEEP_FOREVER)
  {
    SREG = sreg;
    return 0;
  }
#endif

#if HAL_LP_HAS_TIMED_WAKEUP
  if (period != LP_SLEEP_FOREVER)
  {
    wdt_expired = 0;
    wdt_start_interrupt(period);
  }
#endif

  enter_sleep(mode, bod);

#if HAL_LP_HAS_TIMED_WAKEUP
  if (period != LP_SLEEP_FOREVER)
  {
    cli();
    wdt_disable();
    expired = wdt_expired;
  }
#endif

  SREG = sreg;
  return expired;
}
