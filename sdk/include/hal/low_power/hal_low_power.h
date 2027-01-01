#ifndef HAL_LOW_POWER_H
#define HAL_LOW_POWER_H

/**
* @file hal_low_power.h
* @brief Low-power (sleep) modes for AVR microcontrollers.
*
* This library puts the CPU to sleep and, on supported chips, can wake it up
* using the watchdog timer. It does NOT turn peripherals on or off; that is
* left to the user, based on the specific needs of the application.
*
* Timed wake-up support
* -----------------------------------
* LP_HAS_TIMED_WAKEUP is 1 on chips with a watchdog interrupt in WDTCSR or
* WDTCR that is not protected by CCP (e.g. ATmega328P, ATtiny85).
* It is 0 otherwise (e.g. ATmega8/16/32, chips with CCP such as ATtiny841,
* megaAVR 0 and AVR Dx). In that case only LP_SLEEP_FOREVER is available.
*
* Saving power on peripherals
* -----------------------------------
* ADC: it is an analog block and keeps drawing current during sleep while
* enabled. Disable it before sleeping:
* @code
* ADCSRA &= ~_BV(ADEN);
* hal_sleep_enter(LP_MODE_POWER_DOWN, LP_SLEEP_1S, LP_BOD_OFF);
* ADCSRA |= _BV(ADEN);
* @endcode
*
* power_<peripheral>_disable() (see <avr/power.h>) only stops a peripheral's
* clock. This helps in active mode and LP_MODE_IDLE. In deeper modes most
* peripheral clocks are already stopped, so there is little or no gain:
* @code
* power_timer1_disable();
* hal_sleep_enter(LP_MODE_IDLE, LP_SLEEP_1S, LP_BOD_ON);
* power_timer1_enable();
* @endcode
*
* Precautions:
* - Disable the ADC (ADEN = 0) before calling power_adc_disable().
* - Do not disable the peripheral intended to wake up the MCU (for example,
*   Timer2 in LP_MODE_POWER_SAVE or the USART in LP_MODE_IDLE).
* - Before disabling the USART, SPI, or TWI, wait for the transmission to
*   complete.
*
* Waiting for an event without a race condition
* -----------------------------------
* Test the flag with interrupts disabled. hal_sleep_enter() enables them
* right before sleeping and restores SREG on return:
* @code
* cli();
* if (!event_pending) // volatile flag set by an ISR
* {
*   hal_sleep_enter(LP_MODE_POWER_DOWN, LP_SLEEP_FOREVER, LP_BOD_OFF);
* }
* sei();
* @endcode
*
* After a watchdog reset
* -----------------------------------
* The watchdog stays enabled after it resets the chip, possibly with a short
* timeout. At the very beginning of the program, clear WDRF and THEN disable
* the watchdog (save MCUSR first if you need the reset cause):
* @code
* MCUSR &= ~_BV(WDRF);
* wdt_disable();
* @endcode
* Register names and the sequence differ on some chips; check the datasheet.
*/

#include "hal/chip.h"
#include <avr/io.h>
#include <avr/power.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <stdint.h>

typedef enum __attribute__((packed))
{
#ifdef SLEEP_MODE_ADC
  LP_MODE_ADC_NOISE_REDUCTION = SLEEP_MODE_ADC,
#endif

#ifdef SLEEP_MODE_PWR_DOWN
  LP_MODE_POWER_DOWN = SLEEP_MODE_PWR_DOWN,
#endif

#ifdef SLEEP_MODE_PWR_SAVE
  LP_MODE_POWER_SAVE = SLEEP_MODE_PWR_SAVE,
#endif

#ifdef SLEEP_MODE_STANDBY
  LP_MODE_STANDBY = SLEEP_MODE_STANDBY,
#endif

#ifdef SLEEP_MODE_EXT_STANDBY
  LP_MODE_EXTENDED_STANDBY = SLEEP_MODE_EXT_STANDBY,
#endif

  LP_MODE_IDLE = 0x00
} lp_mode_t;

/* Timed values are only valid when LP_HAS_TIMED_WAKEUP is 1. */
typedef enum __attribute__((packed))
{
#ifdef HAL_LP_HAS_TIMED_WAKEUP
#  ifdef WDTO_8S
  LP_SLEEP_8S = WDTO_8S,
#  endif

#  ifdef WDTO_4S
  LP_SLEEP_4S = WDTO_4S,
#  endif

  LP_SLEEP_2S = WDTO_2S,
  LP_SLEEP_1S = WDTO_1S,
  LP_SLEEP_500MS = WDTO_500MS,
  LP_SLEEP_250MS = WDTO_250MS,
  LP_SLEEP_120MS = WDTO_120MS,
  LP_SLEEP_60MS = WDTO_60MS,
  LP_SLEEP_30MS = WDTO_30MS,
  LP_SLEEP_15MS = WDTO_15MS,
#endif

  LP_SLEEP_FOREVER = 0xFF
} lp_period_t;

typedef enum __attribute__((packed))
{
  LP_BOD_ON = 0,
  LP_BOD_OFF = 1
} lp_bod_t;

/**
* @brief Puts the microcontroller into sleep mode.
*
* @param mode   Sleep mode.
* @param period Time until the watchdog wakes up the MCU (approximate value), or
*               LP_SLEEP_FOREVER to wake up only via another interrupt.
* @param bod    LP_BOD_OFF disables the brown-out detector during sleep, provided
*               that the chip and the selected mode support it.
*
* @return 1 if the watchdog period elapsed; 0 if the MCU was woken by
*         another interrupt first, or if @p period is LP_SLEEP_FOREVER.
*         When LP_HAS_TIMED_WAKEUP is 0, a timed @p period returns 0 at once,
*         without sleeping.
*
* @note Interrupts are enabled during sleep, and the original SREG is
*       restored upon return.
* @note With a timed @p period, the library reconfigures the watchdog in
*       interrupt-only mode, clears WDRF (that reset cause is lost) and leaves
*       the watchdog DISABLED upon return. This does not work if the WDTON
*       fuse is programmed.
* @note With LP_SLEEP_FOREVER the watchdog is not touched. If the application
*       uses it as a safety reset, it may reset the chip during sleep.
* @note When LP_HAS_TIMED_WAKEUP is 1, the library defines ISR(WDT_vect), so
*       the application cannot define another one.
*/
uint8_t hal_sleep_enter(lp_mode_t mode, lp_period_t period, lp_bod_t bod);

#endif /* HAL_LOW_POWER_H */