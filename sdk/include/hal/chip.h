#ifndef HAL_CHIP_REGISTERS_H
#define HAL_CHIP_REGISTERS_H

#include <avr/io.h>

/* ---------- General Purpose I/O Registers ---------- */
#ifdef GPIOR0
#  define HAS_GPIOR0             1
#  define HAL_GPIOR0             GPIOR0
#  define HAL_FLAG_SET_R0(bit)   (GPIOR0 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R0(bit) (GPIOR0 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R0(bit)  ((GPIOR0 & (1U << (bit))) != 0U)
#endif

#ifdef GPIOR1
#  define HAS_GPIOR1             1
#  define HAL_GPIOR1             GPIOR1
#  define HAL_FLAG_SET_R1(bit)   (GPIOR1 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R1(bit) (GPIOR1 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R1(bit)  ((GPIOR1 & (1U << (bit))) != 0U)
#endif

#ifdef GPIOR2
#  define HAS_GPIOR2             1
#  define HAL_GPIOR2             GPIOR2
#  define HAL_FLAG_SET_R2(bit)   (GPIOR2 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R2(bit) (GPIOR2 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R2(bit)  ((GPIOR2 & (1U << (bit))) != 0U)
#endif

/* ---------- External Memory registers ---------- */
#if defined(XMCRA) && defined(XMCRB)
#  define HAS_EXTERNAL_MEMORY 1
#endif

/* ---------- EEPROM ---------- */
#if defined(EECR) && defined(E2END)
#  define HAS_EEPROM 1
#endif

/* ---------- Clock Configurations ---------- */
#ifdef OSCCAL
#  define OSCILLATOR_SET_CALIBRATION(val) (OSCCAL = (val))
#endif

#ifndef __ASSEMBLER__
#  include <avr/power.h>

#  ifdef clock_prescale_get
#    define CLOCK_SYSTEM_PRESCALER_SET_FACTOR(div) (clock_prescale_set((div)))
#    define CLOCK_SYSTEM_PRESCALER_GET()           (clock_prescale_get())
#  elif defined(system_clock_prescale_get)
#    define CLOCK_SYSTEM_PRESCALER_SET_FACTOR(div) (system_clock_prescale_set((div)))
#    define CLOCK_SYSTEM_PRESCALER_GET()           (system_clock_prescale_get())
#  else
#    define CLOCK_SYSTEM_PRESCALER_SET_FACTOR(div) (clock_prescale_set((div)))
#    define CLOCK_SYSTEM_PRESCALER_GET()           (clock_prescale_get())
#  endif

#  ifdef timer_clock_prescale_get
#    define CLOCK_TIMER_PRESCALER_SET_FACTOR(div) (timer_clock_prescale_set((div)))
#    define CLOCK_TIMER_PRESCALER_GET()           (timer_clock_prescale_get())
#  endif
#endif

/* ---------- Power Management and Sleep Modes ---------- */
#if (defined(WDTCSR) || defined(WDTCR)) && (defined(WDIE) || defined(WDTIE)) && !defined(CCP)
#  define HAL_LP_HAS_TIMED_WAKEUP 1
#endif

/* ---------- Watchdog Timer ---------- */
#if (defined(MCUSR) || defined(MCUCSR)) && defined(WDRF)
#  define HAL_HAS_WDT 1
#endif

#endif  // HAL_CHIP_REGISTERS_H