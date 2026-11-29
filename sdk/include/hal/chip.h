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

#endif  // HAL_CHIP_REGISTERS