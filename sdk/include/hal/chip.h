#ifndef HAL_CHIP_REGISTERS
#define HAL_CHIP_REGISTERS

#include <avr/io.h>

/* ---------- General Purpose I/O Registers ---------- */
#ifdef GPIOR0
#  define HAS_GPIOR0             1
#  define HAL_GPIOR_0            GPIOR0
#  define HAL_FLAG_SET_R0(bit)   (GPIOR0 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R0(bit) (GPIOR0 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R0(bit)  ((GPIOR0 & (1U << (bit))) != 0U)
#endif

#ifdef GPIOR1
#  define HAS_GPIOR1             1
#  define HAL_GPIOR_1            GPIOR1
#  define HAL_FLAG_SET_R1(bit)   (GPIOR1 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R1(bit) (GPIOR1 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R1(bit)  ((GPIOR1 & (1U << (bit))) != 0U)
#endif

#ifdef GPIOR2
#  define HAS_GPIOR2             1
#  define HAL_GPIOR_2            GPIOR2
#  define HAL_FLAG_SET_R2(bit)   (GPIOR2 |= (1U << (bit)))
#  define HAL_FLAG_CLEAR_R2(bit) (GPIOR2 &= ~(1U << (bit)))
#  define HAL_FLAG_TEST_R2(bit)  ((GPIOR2 & (1U << (bit))) != 0U)
#endif

/* ---------- External Memory registers ---------- */
#if defined(XMCRA) && defined(XMCRB)
#  define HAS_EXTERNAL_MEMORY 1
#endif

/* ---------- EEPROM ---------- */
#ifdef EECR
#  define HAS_EEPROM 1
#endif

/* ---------- Clock Configurations ---------- */
#ifdef OSCCAL
#  define OSCILLATOR_SET_CALIBRATION(val) (OSCCAL = (val))
#endif

#ifndef __ASSEMBLER__
#  ifdef CLKPR
#    include <avr/power.h>

/**
 * CLOCK_PRESCALER_SET_FACTOR(div)
 *
 * Sets the system clock prescaler (CLKPR) using avr-libc's
 * clock_prescale_set(), which handles the required timed sequence
 * (CLKPCE followed by the new value within 4 cycles) safely.
 *
 * Usage:
 *   Pass one of the clock_div_t enumerators defined in <avr/power.h>
 *   for the target device, e.g.:
 *
 *     CLOCK_PRESCALER_SET_FACTOR(clock_div_1);   // no division
 *     CLOCK_PRESCALER_SET_FACTOR(clock_div_8);   // F_CPU / 8
 *
 * Notes:
 *   - The set of valid clock_div_* values depends on the chip, since
 *     clock_div_t is defined per device in <avr/power.h>. Most parts
 *     offer clock_div_1 up to clock_div_256, but some offer fewer.
 *     Check your MCU's datasheet and the avr-libc header before use.
 *   - Do not pass raw integers; stick to the enumerators so the code
 *     fails to compile on devices that do not support a given factor.
 *   - Changing the prescaler at runtime does NOT update F_CPU.
 *     Delays, UART baud rate and timer calculations that depend on
 *     F_CPU must account for the new effective frequency.
 */
#    define CLOCK_PRESCALER_SET_FACTOR(div) (clock_prescale_set((div)))

/** Returns the current prescaler setting as a clock_div_t value. */
#    define CLOCK_PRESCALER_GET() (clock_prescale_get())
#  endif
#endif

#endif  // HAL_CHIP_REGISTERS