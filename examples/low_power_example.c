#include <avr/interrupt.h>
#include <hal/chip.h>
#include <hal/low_power/hal_low_power.h>
#include <util/delay.h>

#define EXAMPLE 1
// #define EXAMPLE 2
// #define EXAMPLE 3

#ifndef EXAMPLE
#  define EXAMPLE 1
#endif

static void setup(void)
{
  MCUSR &= ~_BV(WDRF); /* watchdog may remain enabled after a reset */
  wdt_disable();

  DDRB |= _BV(PB5);
  PORTD |= _BV(PD2);    /* button pull-up */
  ADCSRA &= ~_BV(ADEN); /* enabled ADC draws current while sleeping */
  sei();
}

static void blink(void)
{
  PORTB |= _BV(PB5);
  _delay_ms(50);
  PORTB &= ~_BV(PB5);
}

#if EXAMPLE == 1 /* blinks every ~2 s */

int main(void)
{
  setup();
  for (;;)
  {
    blink();
    hal_sleep_enter(LP_MODE_POWER_DOWN, LP_SLEEP_2S, LP_BOD_OFF);
  }
}

#else /* examples 2 and 3 use the button */

static volatile uint8_t button;

ISR(INT0_vect)
{
  EIMSK &= ~_BV(INT0); /* level-triggered interrupt: disable so it does not repeat */
  button = 1;
}

static void arm_button(void)
{
  while (!(PIND & _BV(PD2))) /* wait for release */
  {
  }
  _delay_ms(20); /* debounce */

  cli();
  button = 0;
  EICRA &= ~(_BV(ISC01) | _BV(ISC00)); /* low level: wakes from power-down */
  EIMSK |= _BV(INT0);
  sei();
}

#  if EXAMPLE == 2 /* sleeps until the button is pressed */

int main(void)
{
  setup();
  for (;;)
  {
    arm_button();

    cli(); /* check and sleep without missing the event */
    if (!button)
    {
      hal_sleep_enter(LP_MODE_POWER_DOWN, LP_SLEEP_FOREVER, LP_BOD_OFF);
    }
    sei();

    blink();
  }
}

#  else /* sleeps ~60 s, or less if the button is pressed */

/* Returns 1 if time expired, 0 if the button woke it early. */
static uint8_t sleep_seconds(uint16_t seconds)
{
  while (seconds > 0)
  {
    lp_period_t period = LP_SLEEP_1S;
    uint8_t step = 1;

    if (seconds >= 8)
    {
      period = LP_SLEEP_8S;
      step = 8;
    }

    cli();
    if (button || !hal_sleep_enter(LP_MODE_POWER_DOWN, period, LP_BOD_OFF))
    {
      sei();
      return 0;
    }
    sei();
    seconds -= step;
  }
  return 1;
}

int main(void)
{
  setup();
  for (;;)
  {
    arm_button();

    if (sleep_seconds(60))
    {
      blink(); /* 1 blink: timeout */
    }
    else
    {
      blink(); /* 2 blinks: button */
      _delay_ms(200);
      blink();
    }
  }
}

#  endif
#endif