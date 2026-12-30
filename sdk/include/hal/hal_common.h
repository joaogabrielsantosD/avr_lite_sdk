#ifndef HAL_COMMON_H
#define HAL_COMMON_H

#include "chip.h"

#include <util/atomic.h>
#include <util/delay.h>

#include "hal/wdt/hal_wdt.h"

#ifndef _NOP
#  define _NOP()               \
    do                         \
    {                          \
      __asm__ volatile("nop"); \
    } while (0)
#endif

#ifndef ATOMIC
#  define ATOMIC(...)                   \
    do                                  \
    {                                   \
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) \
      {                                 \
        __VA_ARGS__;                    \
      }                                 \
    } while (0)
#endif

#ifndef BIT
#  define BIT(b) _BV(b)
#endif

#define clock_cycles_per_us() (F_CPU / 1000000L)
#define clock_cycles_to_ms(a) ((a) / clock_cycles_per_us())
#define us_to_clock_cycles(a) ((a) * clock_cycles_per_us())

#ifdef HAL_HAS_WDT
#  define system_reset() hal_system_reset()
#else
#  define system_reset() ((void) 0)
#endif

#ifndef delay
#  define delay(ms) _delay_ms(ms)
#endif

#ifndef delay_microseconds
#  define delay_microseconds(us) _delay_us((double) us)
#endif

#endif /* HAL_COMMON_H */