#ifndef HAL_COMMON_H
#define HAL_COMMON_H

#include "chip.h"

#include <util/delay.h>

#include "hal/wdt/hal_wdt.h"

#ifndef _NOP
#  define _NOP()               \
    do                         \
    {                          \
      __asm__ volatile("nop"); \
    } while (0)
#endif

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